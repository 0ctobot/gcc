/* Tail call optimization on trees.
   Copyright (C) 2003-2026 Free Software Foundation, Inc.

This file is part of GCC.

GCC is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 3, or (at your option)
any later version.

GCC is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with GCC; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

#include "config.h"
#include "system.h"
#include "coretypes.h"
#include "backend.h"
#include "rtl.h"
#include "tree.h"
#include "gimple.h"
#include "cfghooks.h"
#include "tree-pass.h"
#include "ssa.h"
#include "cgraph.h"
#include "gimple-pretty-print.h"
#include "fold-const.h"
#include "stor-layout.h"
#include "gimple-iterator.h"
#include "gimple-fold.h"
#include "gimplify-me.h"
#include "tree-cfg.h"
#include "tree-into-ssa.h"
#include "tree-dfa.h"
#include "except.h"
#include "tree-eh.h"
#include "dbgcnt.h"
#include "cfganal.h"
#include "cfgloop.h"
#include "intl.h"
#include "common/common-target.h"
#include "ipa-utils.h"
#include "tree-ssa-live.h"
#include "diagnostic-core.h"
#include "gimple-range.h"
#include "alloc-pool.h"
#include "sreal.h"
#include "symbol-summary.h"
#include "ipa-cp.h"
#include "ipa-prop.h"
#include "attribs.h"
#include "asan.h"
#include "target.h"

/* The file implements the tail recursion elimination.  It is also used to
   analyze the tail calls in general, passing the results to the rtl level
   where they are used for sibcall optimization.

   In addition to the standard tail recursion elimination, we handle the most
   trivial cases of making the call tail recursive by creating accumulators.
   For example the following function

   int sum (int n)
   {
     if (n > 0)
       return n + sum (n - 1);
     else
       return 0;
   }

   is transformed into

   int sum (int n)
   {
     int acc = 0;

     while (n > 0)
       acc += n--;

     return acc;
   }

   To do this, we maintain two accumulators (a_acc and m_acc) that indicate
   when we reach the return x statement, we should return a_acc + x * m_acc
   instead.  They are initially initialized to 0 and 1, respectively,
   so the semantics of the function is obviously preserved.  If we are
   guaranteed that the value of the accumulator never change, we
   omit the accumulator.

   There are three cases how the function may exit.  The first one is
   handled in adjust_return_value, the other two in adjust_accumulator_values
   (the second case is actually a special case of the third one and we
   present it separately just for clarity):

   1) Just return x, where x is not in any of the remaining special shapes.
      We rewrite this to a gimple equivalent of return m_acc * x + a_acc.

   2) return f (...), where f is the current function, is rewritten in a
      classical tail-recursion elimination way, into assignment of arguments
      and jump to the start of the function.  Values of the accumulators
      are unchanged.

   3) return a + m * f(...), where a and m do not depend on call to f.
      To preserve the semantics described before we want this to be rewritten
      in such a way that we finally return

      a_acc + (a + m * f(...)) * m_acc = (a_acc + a * m_acc) + (m * m_acc) * f(...).

      I.e. we increase a_acc by a * m_acc, multiply m_acc by m and
      eliminate the tail call to f.  Special cases when the value is just
      added or just multiplied are obtained by setting a = 0 or m = 1.

   TODO -- it is possible to do similar tricks for other operations.  */

/* A structure that describes the tailcall.  */

struct tailcall
{
  /* The iterator pointing to the call statement.  */
  gimple_stmt_iterator call_gsi;

  /* True if it is a call to the current function.  */
  bool tail_recursion;

  /* True if there is __tsan_func_exit call after the call.  */
  bool has_tsan_func_exit;

  /* The return value of the caller is mult * f + add, where f is the return
     value of the call.  */
  tree mult, add;

  /* Next tailcall in the chain.  */
  struct tailcall *next;
};

/* The variables holding the value of multiplicative and additive
   accumulator.  */
static tree m_acc, a_acc;

/* Bitmap with a bit for each function parameter which is set to true if we
   have to copy the parameter for conversion of tail-recursive calls.  */

static bitmap tailr_arg_needs_copy;

static void maybe_error_musttail (gcall *call, const char *err, bool);

/* Returns false when the function is not suitable for tail call optimization
   from some reason (e.g. if it takes variable number of arguments). CALL
   is call to report for.  */

static bool
suitable_for_tail_opt_p (gcall *call, bool diag_musttail)
{
  if (cfun->stdarg)
    {
      maybe_error_musttail (call, _("caller uses stdargs"), diag_musttail);
      return false;
    }

  return true;
}

/* Returns false when the function is not suitable for tail call optimization
   for some reason (e.g. if it takes variable number of arguments).
   This test must pass in addition to suitable_for_tail_opt_p in order to make
   tail call discovery happen. CALL is call to report error for.  */

static bool
suitable_for_tail_call_opt_p (gcall *call, bool diag_musttail)
{
  /* alloca (until we have stack slot life analysis) inhibits
     sibling call optimizations, but not tail recursion.  */
  if (cfun->calls_alloca)
    {
      maybe_error_musttail (call, _("caller uses alloca"), diag_musttail);
      return false;
    }

  /* If we are using sjlj exceptions, we may need to add a call to
     _Unwind_SjLj_Unregister at exit of the function.  Which means
     that we cannot do any sibcall transformations.  */
  if (targetm_common.except_unwind_info (&global_options) == UI_SJLJ
      && current_function_has_exception_handlers ())
    {
      maybe_error_musttail (call, _("caller uses sjlj exceptions"),
			    diag_musttail);
      return false;
    }

  /* Any function that calls setjmp might have longjmp called from
     any called function.  ??? We really should represent this
     properly in the CFG so that this needn't be special cased.  */
  if (cfun->calls_setjmp)
    {
      maybe_error_musttail (call, _("caller uses setjmp"), diag_musttail);
      return false;
    }

  /* Various targets don't handle tail calls correctly in functions
     that call __builtin_eh_return.  */
  if (cfun->calls_eh_return)
    {
      maybe_error_musttail (call, _("caller uses __builtin_eh_return"),
			    diag_musttail);
      return false;
    }

  if (diag_musttail
      && gimple_call_must_tail_p (call)
      && warn_musttail_local_addr)
    for (unsigned int i = 0; i < gimple_call_num_args (call); i++)
      {
	tree arg = gimple_call_arg (call, i);
	if (!POINTER_TYPE_P (TREE_TYPE (arg)))
	  continue;
	if (TREE_CODE (arg) == ADDR_EXPR)
	  {
	    arg = get_base_address (TREE_OPERAND (arg, 0));
	    if (auto_var_in_fn_p (arg, current_function_decl))
	      {
		if (TREE_CODE (arg) == LABEL_DECL)
		  warning_at (gimple_location (call), OPT_Wmusttail_local_addr,
			      "address of label passed to %<musttail%> "
			      "call argument");
		else if (TREE_CODE (arg) == PARM_DECL)
		  warning_at (gimple_location (call), OPT_Wmusttail_local_addr,
			      "address of parameter %qD passed to "
			      "%<musttail%> call argument", arg);
		else if (!DECL_ARTIFICIAL (arg) && DECL_NAME (arg))
		  warning_at (gimple_location (call), OPT_Wmusttail_local_addr,
			      "address of automatic variable %qD passed to "
			      "%<musttail%> call argument", arg);
		else
		  warning_at (gimple_location (call), OPT_Wmusttail_local_addr,
			      "address of local variable passed to "
			      "%<musttail%> call argument");
		suppress_warning (call, OPT_Wmaybe_musttail_local_addr);
	      }
	  }
      }

  return true;
}

/* Return single successor edge ignoring EDGE_EH edges.  */

static edge
single_non_eh_succ_edge (basic_block bb)
{
   edge e, ret = NULL;
   edge_iterator ei;
   FOR_EACH_EDGE (e, ei, bb->succs)
    if ((e->flags & EDGE_EH) == 0)
      {
	gcc_assert (ret == NULL);
	ret = e;
      }
  gcc_assert (ret);
  return ret;
}

/* Checks whether the expression EXPR in stmt AT is independent of the
   statement pointed to by GSI (in a sense that we already know EXPR's value
   at GSI).  We use the fact that we are only called from the chain of
   basic blocks that have only single successor.  Returns the expression
   containing the value of EXPR at GSI.  */

static tree
independent_of_stmt_p (tree expr, gimple *at, gimple_stmt_iterator gsi,
		       bitmap to_move)
{
  basic_block bb, call_bb, at_bb;
  edge e;
  edge_iterator ei;

  if (is_gimple_min_invariant (expr))
    return expr;

  if (TREE_CODE (expr) != SSA_NAME)
    return NULL_TREE;

  if (bitmap_bit_p (to_move, SSA_NAME_VERSION (expr)))
    return expr;

  /* Mark the blocks in the chain leading to the end.  */
  at_bb = gimple_bb (at);
  call_bb = gimple_bb (gsi_stmt (gsi));
  for (bb = call_bb; bb != at_bb; bb = single_non_eh_succ_edge (bb)->dest)
    bb->aux = &bb->aux;
  bb->aux = &bb->aux;

  while (1)
    {
      at = SSA_NAME_DEF_STMT (expr);
      bb = gimple_bb (at);

      /* The default definition or defined before the chain.  */
      if (!bb || !bb->aux)
	break;

      if (bb == call_bb)
	{
	  for (; !gsi_end_p (gsi); gsi_next (&gsi))
	    if (gsi_stmt (gsi) == at)
	      break;

	  if (!gsi_end_p (gsi))
	    expr = NULL_TREE;
	  break;
	}

      if (gimple_code (at) != GIMPLE_PHI)
	{
	  expr = NULL_TREE;
	  break;
	}

      FOR_EACH_EDGE (e, ei, bb->preds)
	if (e->src->aux)
	  break;
      gcc_assert (e);

      expr = PHI_ARG_DEF_FROM_EDGE (at, e);
      if (TREE_CODE (expr) != SSA_NAME)
	{
	  /* The value is a constant.  */
	  break;
	}
    }

  /* Unmark the blocks.  */
  for (bb = call_bb; bb != at_bb; bb = single_non_eh_succ_edge (bb)->dest)
    bb->aux = NULL;
  bb->aux = NULL;

  return expr;
}

enum par { FAIL, OK, TRY_MOVE };

/* Return the type that the accumulators are computed in.

   The accumulators evaluate the operations in the opposite order of the
   recursion, so their intermediate values can overflow even when no operation
   in the original program does.  That overflow must not be undefined, so use
   the unsigned counterpart of any integer type that doesn't wrap on its own.
   Pointers accumulate their offsets in sizetype.  */

static tree
tailcall_accumulator_type (void)
{
  tree ret_type = TREE_TYPE (DECL_RESULT (current_function_decl));
  if (POINTER_TYPE_P (ret_type))
    return sizetype;
  if (ANY_INTEGRAL_TYPE_P (ret_type) && !TYPE_OVERFLOW_WRAPS (ret_type))
    return unsigned_type_for (ret_type);
  return ret_type;
}

/* Return true if the accumulators can absorb an operation of type TYPE.

   The operations following the call have to end at the return value, and the
   only conversions allowed on the way there are no-ops that keep the mode.
   An operation in another kind of type, such as floating-point arithmetic in
   a function returning int, can never reach the return value and has no
   conversion to the accumulator type.  */

static bool
tailcall_accumulates_type_p (tree type)
{
  tree ret_type = TREE_TYPE (DECL_RESULT (current_function_decl));
  if (TYPE_MODE (type) != TYPE_MODE (ret_type))
    return false;
  if (VECTOR_TYPE_P (type))
    return (VECTOR_TYPE_P (ret_type)
	    && tree_int_cst_equal (TYPE_SIZE (type), TYPE_SIZE (ret_type)));
  if (INTEGRAL_TYPE_P (ret_type) || POINTER_TYPE_P (ret_type))
    return INTEGRAL_TYPE_P (type) || POINTER_TYPE_P (type);
  return TREE_CODE (type) == TREE_CODE (ret_type);
}

/* Simulates the effect of an assignment STMT on the return value of the tail
   recursive CALL passed in ASS_VAR.  M and A are the multiplicative and the
   additive factor for the real return value.  */

static par
process_assignment (gassign *stmt,
		    gimple_stmt_iterator call, tree *m,
		    tree *a, tree *ass_var, bitmap to_move)
{
  tree op0, op1 = NULL_TREE, non_ass_var = NULL_TREE;
  tree dest = gimple_assign_lhs (stmt);
  enum tree_code code = gimple_assign_rhs_code (stmt);
  enum gimple_rhs_class rhs_class = get_gimple_rhs_class (code);
  tree src_var = gimple_assign_rhs1 (stmt);

  /* See if this is a simple copy operation of an SSA name to the function
     result.  In that case we may have a simple tail call.  Ignore type
     conversions that can never produce extra code between the function
     call and the function return.  */
  if ((rhs_class == GIMPLE_SINGLE_RHS || gimple_assign_cast_p (stmt))
      && src_var == *ass_var)
    {
      /* Reject a tailcall if the type conversion might need
	 additional code.  */
      if (gimple_assign_cast_p (stmt))
	{
	  if (TYPE_MODE (TREE_TYPE (dest)) != TYPE_MODE (TREE_TYPE (src_var)))
	    return FAIL;

	  /* While say unsigned short vs. unsigned _BitInt(16) can be
	     returned the same on some targets, we don't have a guarantee
	     that is the case on all targets, the ABI can differ, so just
	     punt.  */
	  if (BITINT_TYPE_P (TREE_TYPE (dest))
	      != BITINT_TYPE_P (TREE_TYPE (src_var)))
	    return FAIL;

	  if (BITINT_TYPE_P (TREE_TYPE (dest)))
	    {
	      /* For _BitInt <-> _BitInt we have more target information.
		 For BLKmode we need to punt if it has different size.  */
	      if (wi::to_widest (TYPE_SIZE (TREE_TYPE (dest)))
		  != wi::to_widest (TYPE_SIZE (TREE_TYPE (src_var))))
		return FAIL;
	      struct bitint_info info;
	      unsigned dest_prec = TYPE_PRECISION (TREE_TYPE (dest));
	      bool ok = targetm.c.bitint_type_info (dest_prec, &info);
	      gcc_assert (ok);
	      if (TYPE_PRECISION (TREE_TYPE (dest))
		  <= TYPE_PRECISION (TREE_TYPE (src_var)))
		{
		  /* Narrowing conversion or possibly same precision
		     different sign.  This is fine on bitint_ext_undef
		     targets only.  */
		  if (info.extended != bitint_ext_undef)
		    return FAIL;
		}
	      /* Widening conversion.  This is fine on bitint_ext_full
		 target if signedness is the same.  */
	      else if (info.extended != bitint_ext_full
		       || (TYPE_UNSIGNED (TREE_TYPE (dest))
			   != TYPE_UNSIGNED (TREE_TYPE (src_var))))
		return FAIL;
	    }
	  /* Even if the type modes are the same, if the precision of the
	     type is smaller than mode's precision,
	     reduce_to_bit_field_precision would generate additional code.  */
	  else if (INTEGRAL_TYPE_P (TREE_TYPE (dest))
		   && !type_has_mode_precision_p (TREE_TYPE (dest)))
	    return FAIL;
	}

      *ass_var = dest;
      return OK;
    }

  switch (rhs_class)
    {
    case GIMPLE_BINARY_RHS:
      op1 = gimple_assign_rhs2 (stmt);

      /* Fall through.  */

    case GIMPLE_UNARY_RHS:
      op0 = gimple_assign_rhs1 (stmt);
      break;

    default:
      return FAIL;
    }

  /* Accumulator optimizations will reverse the order of operations.
     We can only do that for floating-point types if we're assuming
     that addition and multiplication are associative.  */
  if (!flag_associative_math)
    if (FLOAT_TYPE_P (TREE_TYPE (DECL_RESULT (current_function_decl))))
      return FAIL;

  /* We at least cannot build -1 for all fixed point types.  */
  if (FIXED_POINT_TYPE_P (TREE_TYPE (DECL_RESULT (current_function_decl))))
    return FAIL;

  if (rhs_class == GIMPLE_UNARY_RHS
      && op0 == *ass_var)
    ;
  else if (op0 == *ass_var
	   && (non_ass_var = independent_of_stmt_p (op1, stmt, call,
						    to_move)))
    ;
  else if (*ass_var
	   && op1 == *ass_var
	   && (non_ass_var = independent_of_stmt_p (op0, stmt, call,
						    to_move)))
    ;
  else
    return TRY_MOVE;

  /* The accumulators don't compute the intermediate values of the original
     order of operations, so they can't preserve its overflow traps.  */
  if (ANY_INTEGRAL_TYPE_P (TREE_TYPE (dest))
      && TYPE_OVERFLOW_TRAPS (TREE_TYPE (dest)))
    return FAIL;

  if (!tailcall_accumulates_type_p (TREE_TYPE (dest)))
    return FAIL;

  tree acc_type = tailcall_accumulator_type ();
  switch (code)
    {
    case PLUS_EXPR:
      *a = fold_convert (acc_type, non_ass_var);
      *ass_var = dest;
      return OK;

    case POINTER_PLUS_EXPR:
      if (op0 != *ass_var)
	return FAIL;
      *a = fold_convert (acc_type, non_ass_var);
      *ass_var = dest;
      return OK;

    case MULT_EXPR:
      *m = fold_convert (acc_type, non_ass_var);
      *ass_var = dest;
      return OK;

    case NEGATE_EXPR:
      *m = build_minus_one_cst (acc_type);
      *ass_var = dest;
      return OK;

    case MINUS_EXPR:
      non_ass_var = fold_convert (acc_type, non_ass_var);
      if (*ass_var == op0)
	*a = fold_build1 (NEGATE_EXPR, acc_type, non_ass_var);
      else
        {
	  *m = build_minus_one_cst (acc_type);
	  *a = fold_build1 (NEGATE_EXPR, acc_type, non_ass_var);
        }

      *ass_var = dest;
      return OK;

    default:
      return FAIL;
    }
}

/* Propagate VAR through phis on edge E.  */

static tree
propagate_through_phis (tree var, edge e)
{
  basic_block dest = e->dest;
  gphi_iterator gsi;

  for (gsi = gsi_start_phis (dest); !gsi_end_p (gsi); gsi_next (&gsi))
    {
      gphi *phi = gsi.phi ();
      if (PHI_ARG_DEF_FROM_EDGE (phi, e) == var)
        return PHI_RESULT (phi);
    }
  return var;
}

/* Report an error for failing to tail convert must call CALL
   with error message ERR. Also clear the flag to prevent further
   errors.  */

static void
maybe_error_musttail (gcall *call, const char *err, bool diag_musttail)
{
  if (gimple_call_must_tail_p (call) && diag_musttail)
    {
      error_at (gimple_location (call), "cannot tail-call: %s", err);
      /* Avoid another error. ??? If there are multiple reasons why tail
	 calls fail it might be useful to report them all to avoid
	 whack-a-mole for the user. But currently there is too much
	 redundancy in the reporting, so keep it simple.  */
      gimple_call_set_must_tail (call, false); /* Avoid another error.  */
      gimple_call_set_tail (call, false);
    }
  if (dump_file && (dump_flags & TDF_DETAILS))
    {
      fprintf (dump_file, "Cannot tail-call: %s: ", err);
      print_gimple_stmt (dump_file, call, 0, TDF_SLIM);
    }
}

/* Return true if there is no real work performed in the exception
   path starting at BB and it will in the end result in external exception.
   Search at most CNT basic blocks (so that we don't need to do trivial
   loop discovery).  */
static bool
empty_eh_cleanup (basic_block bb, int *eh_has_tsan_func_exit, int cnt)
{
  if (EDGE_COUNT (bb->succs) > 1)
    return false;

  for (gimple_stmt_iterator gsi = gsi_after_labels (bb); !gsi_end_p (gsi);
       gsi_next (&gsi))
    {
      gimple *g = gsi_stmt (gsi);
      if (is_gimple_debug (g) || gimple_clobber_p (g))
	continue;
      if (eh_has_tsan_func_exit
	  && !*eh_has_tsan_func_exit
	  && sanitize_flags_p (SANITIZE_THREAD)
	  && gimple_call_builtin_p (g, BUILT_IN_TSAN_FUNC_EXIT))
	{
	  *eh_has_tsan_func_exit = 1;
	  continue;
	}
      if (eh_has_tsan_func_exit
	  && sanitize_flags_p (SANITIZE_ADDRESS)
	  && asan_mark_p (g, ASAN_MARK_POISON))
	continue;
      if (is_gimple_resx (g))
	{
	  if (stmt_can_throw_external (cfun, g))
	    return true;
	  if (single_succ_p (bb)
	      && (single_succ_edge (bb)->flags & EDGE_EH)
	      && cnt > 1)
	    return empty_eh_cleanup (single_succ (bb), eh_has_tsan_func_exit,
				     cnt - 1);
	}
      return false;
    }
  if (!single_succ_p (bb))
    return false;
  if (cnt == 1)
    return false;
  return empty_eh_cleanup (single_succ (bb), eh_has_tsan_func_exit, cnt - 1);
}

/* Argument for compute_live_vars/live_vars_at_stmt and what compute_live_vars
   returns.  Computed lazily, but just once for the function.  */
static live_vars_map *live_vars;
static live_vars_ssa_cache *live_vars_cache;
static vec<bitmap_head> live_vars_vec;

/* DECL_UIDs of the local variables and parameters whose address gets used as
   something other than a pointer.  Computed lazily, but just once for the
   function.  */
static bitmap exposed_vars;

/* DECL_UIDs of the variables whose address went into a call whose result is
   followed rather than making them exposed, and SSA_NAME_VERSIONs of those
   results.  Computed along with EXPOSED_VARS.  */
static bitmap revealed_vars;
static bitmap revealed_results;

/* SSA_NAME_VERSIONs of the names that may depend on one of REVEALED_RESULTS in
   a way that REVEALED_NAMES_CALL can tell, or that any call can if
   REVEALED_NAMES_ANY_CALL is set.  Computed by compute_revealed_names, along
   with the dominance frontiers it needs, which are kept for the function.  */
static bitmap revealed_names;
static gcall *revealed_names_call;
static bool revealed_names_any_call;
static unsigned int revealed_names_runs;
static bitmap_head *revealed_frontiers;

/* Whether a block that can reach REVEALED_NAMES_CALL, or any block if
   REVEALED_NAMES_ANY_CALL is set, ends in a branch on one of REVEALED_NAMES.
   Computed along with them.  */
static bool revealed_names_branch;

/* If the pointer VAL may point to any of VARS, move those variables out of VARS
   and into EXPOSED_VARS.  VAL is left alone if it isn't a pointer.  */

static void
mark_exposed_vars (tree val, vec<tree> &vars)
{
  if ((TREE_CODE (val) != SSA_NAME && TREE_CODE (val) != ADDR_EXPR)
      || !POINTER_TYPE_P (TREE_TYPE (val)))
    return;

  for (unsigned int i = 0; i < vars.length ();)
    if (ptr_deref_may_alias_decl_p (val, vars[i]))
      {
	bitmap_set_bit (exposed_vars, DECL_UID (vars[i]));
	vars.unordered_remove (i);
      }
    else
      i++;
}

/* If the pointer VAL may point to any of VARS, add those variables to
   REVEALED_VARS and the call result LHS to REVEALED_RESULTS.  */

static void
mark_revealed_vars (tree val, tree lhs, const vec<tree> &vars)
{
  if ((TREE_CODE (val) != SSA_NAME && TREE_CODE (val) != ADDR_EXPR)
      || !POINTER_TYPE_P (TREE_TYPE (val)))
    return;

  for (tree var : vars)
    if (ptr_deref_may_alias_decl_p (val, var))
      {
	bitmap_set_bit (revealed_vars, DECL_UID (var));
	bitmap_set_bit (revealed_results, SSA_NAME_VERSION (lhs));
      }
}

/* Return the DECL_PT_UID of the only variable that the pointer VAL can point
   into, or 0 if there isn't one.  */

static unsigned int
only_pointee_uid (tree val)
{
  unsigned int uid;
  if (TREE_CODE (val) == ADDR_EXPR)
    {
      tree base = get_base_address (TREE_OPERAND (val, 0));
      return base && DECL_P (base) ? DECL_PT_UID (base) : 0;
    }

  const pt_solution *pt;
  if (TREE_CODE (val) == SSA_NAME
      && POINTER_TYPE_P (TREE_TYPE (val))
      && (pt = ssa_name_pt_solution (val))
      && pt_solution_singleton_or_null_p (pt, &uid))
    return uid;

  return 0;
}

/* Return true if comparing or subtracting A and B gives a result that depends
   on where a variable they may point to is located.  A null check doesn't,
   since the address of a variable is never null.  Neither does using two
   pointers into the same variable, since then only their offsets matter.  */

static bool
pointer_pair_exposes_address_p (tree a, tree b)
{
  if (integer_zerop (a) || integer_zerop (b))
    return false;

  unsigned int uid = only_pointee_uid (a);
  return !uid || uid != only_pointee_uid (b);
}

/* Describes an integer that has the width of a pointer and holds the address of
   a variable plus some offset: the pointer that the address was converted from,
   and whether the offset has a part that isn't constant.  */
struct address_int
{
  tree ptr;
  bool variable_offset_p;
};

typedef hash_map<tree, address_int> address_map;

/* Return true if the use of the integer NAME in STMT may depend on where the
   variable whose address it holds is located.  ADDRESSES describes all the
   integers that hold the address of a variable.

   Moving the address by an offset only makes another such integer, and
   checking two of them for equality only compares the offsets if they belong
   to the same variable.  An access through a pointer made from NAME is harmless
   as well, but only if it's known to stay within the variable, since the
   address would decide which part of any other object is accessed.  */

static bool
integer_use_exposes_address_p (tree name, gimple *stmt,
			       address_map &addresses)
{
  address_int *address = addresses.get (name);
  auto same_var_p = [&] (tree val)
    {
      address_int *other = addresses.get (val);
      return other && !pointer_pair_exposes_address_p (address->ptr,
						       other->ptr);
    };

  if (is_gimple_debug (stmt))
    return false;

  if (gphi *phi = dyn_cast <gphi *> (stmt))
    {
      for (unsigned int i = 0; i < gimple_phi_num_args (phi); i++)
	if (!same_var_p (gimple_phi_arg_def (phi, i)))
	  return true;
      return false;
    }

  if (gcond *cond = dyn_cast <gcond *> (stmt))
    return ((gimple_cond_code (cond) != EQ_EXPR
	     && gimple_cond_code (cond) != NE_EXPR)
	    || !same_var_p (gimple_cond_lhs (cond))
	    || !same_var_p (gimple_cond_rhs (cond)));

  if (!is_gimple_assign (stmt))
    return true;

  tree lhs = gimple_assign_lhs (stmt);
  switch (gimple_assign_rhs_code (stmt))
    {
    case PLUS_EXPR:
      return (addresses.get (gimple_assign_rhs1 (stmt))
	      && addresses.get (gimple_assign_rhs2 (stmt)));

    case MINUS_EXPR:
      return addresses.get (gimple_assign_rhs2 (stmt));

    CASE_CONVERT:
      /* The address plus a constant only points into the variable.  Points-to
	 information says so as well, but a pointer that was made after it got
	 computed doesn't have any.  */
      if (POINTER_TYPE_P (TREE_TYPE (lhs)))
	return (address->variable_offset_p
		&& pointer_pair_exposes_address_p (lhs, address->ptr));
      return (!INTEGRAL_TYPE_P (TREE_TYPE (lhs))
	      || (TYPE_PRECISION (TREE_TYPE (lhs))
		  != TYPE_PRECISION (TREE_TYPE (name))));

    default:
      return true;
    }
}

/* Mark the variables whose location matters for what the integers in NAMES are
   used for.  These are the integers in ADDRESSES that the address of a variable
   was converted to.  The loop optimizers step through an array with such an
   integer instead of a pointer, which says nothing about the address.  */

static void
mark_integer_exposed_vars (vec<tree> &names, address_map &addresses,
			   vec<tree> &vars)
{
  use_operand_p use_p;
  imm_use_iterator iter;

  /* Add the integers that hold one of the addresses at another offset.  */
  for (unsigned int i = 0; i < names.length (); i++)
    {
      address_int from = *addresses.get (names[i]);
      FOR_EACH_IMM_USE_FAST (use_p, iter, names[i])
	{
	  tree lhs = NULL_TREE;
	  address_int to = from;
	  if (gphi *phi = dyn_cast <gphi *> (USE_STMT (use_p)))
	    lhs = gimple_phi_result (phi);
	  else if (gassign *assign = dyn_cast <gassign *> (USE_STMT (use_p)))
	    {
	      enum tree_code code = gimple_assign_rhs_code (assign);
	      if (code == PLUS_EXPR || code == MINUS_EXPR)
		{
		  lhs = gimple_assign_lhs (assign);
		  if (TREE_CODE (gimple_assign_rhs2 (assign)) != INTEGER_CST)
		    to.variable_offset_p = true;
		}
	      else if (CONVERT_EXPR_CODE_P (code))
		lhs = gimple_assign_lhs (assign);
	    }
	  if (!lhs || !INTEGRAL_TYPE_P (TREE_TYPE (lhs)))
	    continue;

	  bool existed;
	  address_int &known = addresses.get_or_insert (lhs, &existed);
	  if (!existed)
	    known = to;
	  else if (to.variable_offset_p && !known.variable_offset_p)
	    known.variable_offset_p = true;
	  else
	    continue;
	  names.safe_push (lhs);
	}
    }

  for (tree name : names)
    FOR_EACH_IMM_USE_FAST (use_p, iter, name)
      if (integer_use_exposes_address_p (name, USE_STMT (use_p), addresses))
	{
	  mark_exposed_vars (addresses.get (name)->ptr, vars);
	  break;
	}
}

/* Mark the variables whose address may reach a non-pointer value through the
   assignment STMT.  If it converts the address of a single variable to an
   integer, add that to NAMES and ADDRESSES instead, since what the integer is
   used for can only be judged once all of them are known.  */

static void
mark_assign_exposed_vars (gassign *stmt, vec<tree> &vars, vec<tree> &names,
			  address_map &addresses)
{
  enum tree_code code = gimple_assign_rhs_code (stmt);
  tree lhs = gimple_assign_lhs (stmt);

  /* Points-to analysis follows an address from one pointer to another.  */
  if (TREE_CODE (lhs) == SSA_NAME
      && POINTER_TYPE_P (TREE_TYPE (lhs))
      && (code == SSA_NAME
	  || code == ADDR_EXPR
	  || code == POINTER_PLUS_EXPR
	  || code == COND_EXPR
	  || CONVERT_EXPR_CODE_P (code)))
    return;

  if ((TREE_CODE_CLASS (code) == tcc_comparison || code == POINTER_DIFF_EXPR)
      && !pointer_pair_exposes_address_p (gimple_assign_rhs1 (stmt),
					  gimple_assign_rhs2 (stmt)))
    return;

  if (CONVERT_EXPR_CODE_P (code) && INTEGRAL_TYPE_P (TREE_TYPE (lhs)))
    {
      tree ptr = gimple_assign_rhs1 (stmt);
      if (only_pointee_uid (ptr)
	  && !(TREE_CODE (ptr) == SSA_NAME && !ptr_nonnull_p (ptr))
	  && (TYPE_PRECISION (TREE_TYPE (lhs))
	      == TYPE_PRECISION (TREE_TYPE (ptr))))
	{
	  addresses.put (lhs, { ptr, false });
	  names.safe_push (lhs);
	  return;
	}
    }

  /* Everything else gives the address to a non-pointer, including a store,
     since memory can be read back as anything.  */
  for (unsigned int i = 1; i < gimple_num_ops (stmt); i++)
    {
      tree op = gimple_op (stmt, i);
      if (!op)
	continue;

      if (TREE_CODE (op) == CONSTRUCTOR)
	{
	  unsigned int j;
	  tree val;
	  FOR_EACH_CONSTRUCTOR_VALUE (CONSTRUCTOR_ELTS (op), j, val)
	    mark_exposed_vars (val, vars);
	  continue;
	}

      /* See through a register reinterpreted as another type or broken into
	 pieces.  A memory reference only reads through the address.  */
      while (handled_component_p (op))
	op = TREE_OPERAND (op, 0);
      mark_exposed_vars (op, vars);
    }
}

/* Return true if NAME can only decide branches or become the return value of
   this function.  */

static bool
only_branched_on_or_returned_p (tree name, bitmap visited)
{
  if (!bitmap_set_bit (visited, SSA_NAME_VERSION (name)))
    return true;

  use_operand_p use_p;
  imm_use_iterator iter;
  FOR_EACH_IMM_USE_FAST (use_p, iter, name)
    {
      gimple *use_stmt = USE_STMT (use_p);
      if (is_gimple_debug (use_stmt)
	  || gimple_code (use_stmt) == GIMPLE_COND
	  || gimple_code (use_stmt) == GIMPLE_RETURN)
	continue;

      gphi *phi = dyn_cast <gphi *> (use_stmt);
      if (!phi || !only_branched_on_or_returned_p (gimple_phi_result (phi),
						   visited))
	return false;
    }
  return true;
}

/* Mark the variables whose address may reach a result of the call STMT.  A
   call that keeps or stores the address makes it escape instead.

   Only an unused argument can be ruled out from the callee's EAF flags.  They
   say an argument isn't returned even if the result comes from a comparison or
   a subtraction of pointers, since modref doesn't follow those.  That goes for
   a pointer result as well, which points-to analysis then takes to be
   unrelated to the variable.

   A result that's a pointer or that's only branched on doesn't expose the
   variable right away, since most such calls are a lookup or a check followed
   by an early return, and refusing every tail call in their callers would be
   costly.  It's followed through REVEALED_NAMES instead.  That's done for any
   of ALL_VARS, including the ones already moved out of VARS, since a leaf
   builtin doesn't care whether the address is exposed, only whether it can get
   the address.  */

static void
mark_call_exposed_vars (gcall *stmt, vec<tree> &vars,
			const vec<tree> &all_vars)
{
  tree lhs = gimple_call_lhs (stmt);
  if (!lhs
      || gimple_call_internal_p (stmt)
      || (gimple_call_builtin_p (stmt, BUILT_IN_NORMAL)
	  && (gimple_call_flags (stmt) & ECF_LEAF)))
    return;

  bool follow_p = false;
  if (TREE_CODE (lhs) == SSA_NAME)
    {
      auto_bitmap visited;
      follow_p = (POINTER_TYPE_P (TREE_TYPE (lhs))
		  || only_branched_on_or_returned_p (lhs, visited));
    }

  auto mark_val = [&] (tree val)
    {
      if (follow_p)
	mark_revealed_vars (val, lhs, all_vars);
      else
	mark_exposed_vars (val, vars);
    };

  for (unsigned int i = 0; i < gimple_call_num_args (stmt); i++)
    if (!(gimple_call_arg_flags (stmt, i) & EAF_UNUSED))
      mark_val (gimple_call_arg (stmt, i));

  if (gimple_call_chain (stmt)
      && !(gimple_call_static_chain_flags (stmt) & EAF_UNUSED))
    mark_val (gimple_call_chain (stmt));
}

/* Add NAME to REVEALED_NAMES and, if it wasn't there yet, to WORKLIST.  */

static void
mark_revealed_name (tree name, vec<tree> &worklist)
{
  if (bitmap_set_bit (revealed_names, SSA_NAME_VERSION (name)))
    worklist.safe_push (name);
}

/* Fill REVEALED_NAMES with REVEALED_RESULTS and every name that may depend on
   one of them in a way the tail call CALL can tell, or any call if CALL is
   NULL.

   A statement using such a name passes that on to all of its definitions.
   That includes its virtual definition, since a store can leave the value in
   memory and everything after it can read that memory back.

   A branch on such a name passes it on to the PHIs that can tell which way the
   branch went, including the virtual ones.  Those are the PHIs in the iterated
   dominance frontier of the branch's successors, the same blocks that would
   need a PHI for a definition placed in either arm.  This covers the loop
   header PHIs of a search loop that stops once the result says it found the
   address, as well as a value picked by the result.

   Only the blocks that can reach CALL matter, since a definition anywhere else
   can only reach blocks that can't reach CALL either.  A branch with just one
   successor among them went that way every time it ran on a path to CALL, so
   no value CALL gets was picked by the outcome and the branch passes nothing
   on.  That's the case for an early return on the result, even one nested in
   an arm or a loop, while a search loop reaches CALL both by stopping and by
   going around again.  Reaching CALL still tells which way the branch went,
   which is enough to confirm a guess of the address that CALL then gets
   handed, so any such branch sets REVEALED_NAMES_BRANCH.  */

static void
propagate_revealed_names (gcall *call)
{
  auto_vec<tree> names;
  unsigned int i;
  bitmap_iterator bi;
  EXECUTE_IF_SET_IN_BITMAP (revealed_results, 0, i, bi)
    {
      bitmap_set_bit (revealed_names, i);
      names.safe_push (ssa_name (i));
    }

  basic_block bb;
  if (!revealed_frontiers)
    {
      revealed_frontiers = XNEWVEC (bitmap_head,
				    last_basic_block_for_fn (cfun));
      FOR_EACH_BB_FN (bb, cfun)
	bitmap_initialize (&revealed_frontiers[bb->index],
			   &bitmap_default_obstack);
      calculate_dominance_info (CDI_DOMINATORS);
      compute_dominance_frontiers (revealed_frontiers);
    }

  /* REACHES holds the blocks that can reach CALL, the one holding it included,
     and is left empty if CALL is NULL.  */
  auto_sbitmap reaches (last_basic_block_for_fn (cfun));
  bitmap_clear (reaches);
  if (call)
    {
      auto_vec<basic_block> stack;
      bitmap_set_bit (reaches, gimple_bb (call)->index);
      stack.safe_push (gimple_bb (call));
      while (!stack.is_empty ())
	{
	  edge e;
	  edge_iterator ei;
	  FOR_EACH_EDGE (e, ei, stack.pop ()->preds)
	    if (bitmap_set_bit (reaches, e->src->index))
	      stack.safe_push (e->src);
	}
    }
  auto can_reach_call = [&] (basic_block bb)
    {
      return !call || bitmap_bit_p (reaches, bb->index);
    };

  /* BLOCKS holds the blocks whose frontier still needs a look.  Every block
     goes through it once and has its PHIs marked once, which keeps this linear
     unlike running compute_idf again for each newly found branch.  */
  auto_vec<int> blocks;
  auto_bitmap queued_blocks, phi_blocks;
  while (!names.is_empty () || !blocks.is_empty ())
    {
      if (!blocks.is_empty ())
	{
	  EXECUTE_IF_SET_IN_BITMAP (&revealed_frontiers[blocks.pop ()], 0,
				    i, bi)
	    if (can_reach_call (BASIC_BLOCK_FOR_FN (cfun, i))
		&& bitmap_set_bit (phi_blocks, i))
	      {
		for (gphi_iterator gsi
		       = gsi_start_phis (BASIC_BLOCK_FOR_FN (cfun, i));
		     !gsi_end_p (gsi); gsi_next (&gsi))
		  mark_revealed_name (gimple_phi_result (gsi.phi ()), names);
		if (bitmap_set_bit (queued_blocks, i))
		  blocks.safe_push (i);
	      }
	  continue;
	}

      tree name = names.pop ();
      use_operand_p use_p;
      imm_use_iterator iter;
      FOR_EACH_IMM_USE_FAST (use_p, iter, name)
	{
	  gimple *stmt = USE_STMT (use_p);
	  if (is_gimple_debug (stmt) || !can_reach_call (gimple_bb (stmt)))
	    continue;

	  if (gphi *phi = dyn_cast <gphi *> (stmt))
	    {
	      mark_revealed_name (gimple_phi_result (phi), names);
	      continue;
	    }

	  ssa_op_iter op_iter;
	  tree def;
	  FOR_EACH_SSA_TREE_OPERAND (def, stmt, op_iter, SSA_OP_ALL_DEFS)
	    mark_revealed_name (def, names);

	  if (stmt_ends_bb_p (stmt) && EDGE_COUNT (gimple_bb (stmt)->succs) > 1)
	    {
	      revealed_names_branch = true;
	      edge e;
	      edge_iterator ei;
	      unsigned int reaching = 0;
	      FOR_EACH_EDGE (e, ei, gimple_bb (stmt)->succs)
		if (e->dest != EXIT_BLOCK_PTR_FOR_FN (cfun)
		    && can_reach_call (e->dest))
		  reaching++;
	      if (call && reaching < 2)
		continue;
	      FOR_EACH_EDGE (e, ei, gimple_bb (stmt)->succs)
		if (e->dest != EXIT_BLOCK_PTR_FOR_FN (cfun)
		    && can_reach_call (e->dest)
		    && bitmap_set_bit (queued_blocks, e->dest->index))
		  blocks.safe_push (e->dest->index);
	    }
	}
    }
}

/* Make REVEALED_NAMES hold what the tail call CALL can tell from the results
   in REVEALED_RESULTS.  Each run walks the part of the function that can reach
   CALL, so once 32 calls had a run of their own, a single run that holds for
   any call takes over to keep the cost bounded.  */

static void
compute_revealed_names (gcall *call)
{
  if (revealed_names_any_call || revealed_names_call == call)
    return;
  if (++revealed_names_runs > 32)
    {
      revealed_names_any_call = true;
      call = NULL;
    }
  bitmap_clear (revealed_names);
  revealed_names_branch = false;
  revealed_names_call = call;
  propagate_revealed_names (call);
}

/* Compute EXPOSED_VARS and REVEALED_RESULTS.  Points-to information only exists
   for pointers, so it cannot say whether an integer holds the address of a
   local variable, or a piece of the address.  But the address has to become a
   non-pointer somewhere: it gets converted, used in arithmetic or a
   comparison, stored in memory, or passed to a call that computes its result
   from it.  A variable whose address never does any of that cannot influence
   any non-pointer value computed by this function, whether through data or a
   branch, and that holds regardless of how many steps a value takes on its way
   to a tail call.

   Asm operands aren't considered since points-to analysis already makes the
   address of any such operand escape.  What a callee writes to memory after
   only comparing, subtracting, or branching on the address isn't caught, since
   nothing tells it apart from a callee that doesn't look at the address.  */

static void
compute_exposed_vars (void)
{
  exposed_vars = BITMAP_ALLOC (NULL);
  revealed_vars = BITMAP_ALLOC (NULL);
  revealed_results = BITMAP_ALLOC (NULL);
  revealed_names = BITMAP_ALLOC (NULL);

  auto_vec<tree> vars;
  unsigned int idx;
  tree var;
  FOR_EACH_LOCAL_DECL (cfun, idx, var)
    if (TREE_CODE (var) != PARM_DECL
	&& auto_var_in_fn_p (var, cfun->decl)
	&& may_be_aliased (var))
      vars.safe_push (var);
  for (var = DECL_ARGUMENTS (cfun->decl); var; var = DECL_CHAIN (var))
    if (may_be_aliased (var))
      vars.safe_push (var);
  if (vars.is_empty ())
    return;
  auto_vec<tree> all_vars;
  all_vars.safe_splice (vars);
  auto_vec<tree> names;
  address_map addresses;

  basic_block bb;
  FOR_EACH_BB_FN (bb, cfun)
    for (gimple_stmt_iterator gsi = gsi_start_bb (bb); !gsi_end_p (gsi);
	 gsi_next (&gsi))
      {
	gimple *stmt = gsi_stmt (gsi);
	if (gassign *assign = dyn_cast <gassign *> (stmt))
	  mark_assign_exposed_vars (assign, vars, names, addresses);
	else if (gcall *call = dyn_cast <gcall *> (stmt))
	  mark_call_exposed_vars (call, vars, all_vars);
	else if (gcond *cond = dyn_cast <gcond *> (stmt))
	  {
	    tree lhs = gimple_cond_lhs (cond), rhs = gimple_cond_rhs (cond);
	    if (pointer_pair_exposes_address_p (lhs, rhs))
	      {
		mark_exposed_vars (lhs, vars);
		mark_exposed_vars (rhs, vars);
	      }
	  }
      }
  mark_integer_exposed_vars (names, addresses, vars);
}

/* Return true if the tail call CALL may be able to see the address of the local
   variable or parameter VAR, even if it never accesses VAR through that
   address.  The call starts on top of the frame holding VAR once it's a tail
   call, or reuses that frame in the case of tail recursion.  Either way, an
   object of the callee can then share the address of VAR while VAR is still
   live, so comparing the two addresses gives the wrong answer.  */

static bool
call_may_see_address_p (gcall *call, tree var)
{
  int flags = gimple_call_flags (call);
  bool leaf_builtin = (gimple_call_builtin_p (call, BUILT_IN_NORMAL)
		       && (flags & ECF_LEAF));

  /* Any call can read an escaped address back from memory, except for a leaf
     builtin, which doesn't run any code of ours.  */
  if (!leaf_builtin && pt_solution_includes (&cfun->gimple_df->escaped, var))
    return true;

  /* A leaf builtin also has no objects of its own that a caller could compare
     against, so it doesn't matter if a non-pointer it's handed was computed
     from the address.  Any other call can make use of such a value.  */
  if (!leaf_builtin)
    {
      if (!exposed_vars)
	compute_exposed_vars ();
      if (bitmap_bit_p (exposed_vars, DECL_UID (var)))
	return true;
    }

  auto pointer_may_hold_address_p = [var] (tree val)
    {
      return (POINTER_TYPE_P (TREE_TYPE (val))
	      && !CONSTANT_CLASS_P (val)
	      && ptr_deref_may_alias_decl_p (val, var));
    };

  for (unsigned int i = 0; i < gimple_call_num_args (call); i++)
    if (pointer_may_hold_address_p (gimple_call_arg (call, i)))
      return true;

  return (gimple_call_chain (call)
	  && pointer_may_hold_address_p (gimple_call_chain (call)));
}

/* Return true if the address of VAR, as learned from the result of an earlier
   call, may reach the tail call CALL.  That takes an operand depending on such
   a result, however narrow, or memory depending on it that the callee can
   read, because a few narrow pieces are enough to rebuild the address.  A
   value computed from what was available before the earlier call, such as a
   parameter, can also be a guess of the address that the result merely
   confirmed.  Once a branch on the result can lead to CALL, any operand that
   isn't invariant therefore counts as well, which gives up tail calls after
   something like an early return on a failed lookup.  A leaf builtin such as
   memcpy () runs none of our code and only follows the operands it's handed,
   so for one of those an address left in memory doesn't count, and a const
   one is left alone.  Its operands still count, including the length handed
   to memcpy (), which decides how far past its pointer the builtin reads.
   This misses a guess that's a constant or that the callee reads from memory,
   since refusing those too would give up nearly every tail call after such a
   branch.  */

static bool
call_may_get_revealed_address_p (gcall *call, tree var)
{
  int flags = gimple_call_flags (call);
  bool leaf_builtin = (gimple_call_builtin_p (call, BUILT_IN_NORMAL)
		       && (flags & ECF_LEAF));
  if (leaf_builtin && (flags & ECF_CONST))
    return false;

  if (!exposed_vars)
    compute_exposed_vars ();
  if (!bitmap_bit_p (revealed_vars, DECL_UID (var)))
    return false;
  compute_revealed_names (call);

  /* Reaching CALL after a branch on the result can confirm a guess of the
     address, and any operand can hand that guess over.  */
  if (revealed_names_branch)
    {
      for (unsigned int i = 0; i < gimple_call_num_args (call); i++)
	if (!is_gimple_min_invariant (gimple_call_arg (call, i)))
	  return true;
      if (gimple_call_chain (call)
	  && !is_gimple_min_invariant (gimple_call_chain (call)))
	return true;
    }

  ssa_op_iter iter;
  tree use;
  FOR_EACH_SSA_TREE_OPERAND (use, call, iter, SSA_OP_ALL_USES)
    if (bitmap_bit_p (revealed_names, SSA_NAME_VERSION (use)))
      {
	if (leaf_builtin && virtual_operand_p (use))
	  continue;
	return true;
      }
  return false;
}

/* Finds tailcalls falling into basic block BB when coming from edge ESUCC (or
   NULL).  The list of found tailcalls is added to the start of RET.
   When ONLY_MUSTTAIL is set only handle musttail.
   Update OPT_TAILCALLS as output parameter.  If DIAG_MUSTTAIL, diagnose
   failures for musttail calls.  RETRY_TSAN_FUNC_EXIT is initially 0 and
   in that case the last call is attempted to be tail called, including
   __tsan_func_exit with -fsanitize=thread.  It is set to -1 if we
   detect __tsan_func_exit call and in that case tree_optimize_tail_calls_1
   will retry with it set to 1 (regardless of whether turning the
   __tsan_func_exit was successfully detected as tail call or not) and that
   will allow turning musttail calls before that call into tail calls as well
   by adding __tsan_func_exit call before the call.
   IGNORED_EDGES, MUST_SEE_BBS and SEEN_CONDS are used in recursive calls
   when handling GIMPLE_CONDs for cleanups.  */

static void
find_tail_calls (basic_block bb, edge esucc, struct tailcall **ret,
		 bool only_musttail, bool &opt_tailcalls, bool diag_musttail,
		 int &retry_tsan_func_exit, hash_set<edge> *ignored_edges,
		 bitmap must_see_bbs, bitmap seen_conds)
{
  tree ass_var = NULL_TREE, ret_var, func, param;
  gimple *stmt;
  gcall *call = NULL;
  gimple_stmt_iterator gsi, agsi;
  bool tail_recursion;
  struct tailcall *nw;
  edge e;
  tree m, a;
  basic_block abb;
  size_t idx;
  tree var;
  bool only_tailr = false;
  bool has_tsan_func_exit = false;
  int eh_has_tsan_func_exit = -1;
  bool delete_ignored_edges = false;
  bool free_seen_conds = false;

  if (!single_succ_p (bb)
      && (EDGE_COUNT (bb->succs) || !cfun->has_musttail || !diag_musttail))
    {
      if (EDGE_COUNT (bb->succs) == 2
	  && esucc
	  && cfun->has_musttail
	  && diag_musttail
	  && (EDGE_SUCC (bb, 0)->flags & (EDGE_TRUE_VALUE | EDGE_FALSE_VALUE))
	  && (EDGE_SUCC (bb, 1)->flags & (EDGE_TRUE_VALUE | EDGE_FALSE_VALUE))
	  && (stmt = last_nondebug_stmt (bb))
	  && gimple_code (stmt) == GIMPLE_COND)
	;
      else if (esucc
	       && cfun->has_musttail
	       && diag_musttail
	       && (stmt = last_nondebug_stmt (bb))
	       && gimple_code (stmt) == GIMPLE_SWITCH)
	;
      /* If there is an abnormal edge assume it's the only extra one.
	 Tolerate that case so that we can give better error messages
	 for musttail later.  */
      else if (!has_abnormal_or_eh_outgoing_edge_p (bb))
	{
	  if (dump_file)
	    fprintf (dump_file, "Basic block %d has extra exit edges\n",
		     bb->index);
	  return;
	}
      if (!cfun->has_musttail)
	return;
    }

  bool bad_stmt = false;
  gimple *last_stmt = nullptr;
  for (gsi = gsi_last_bb (bb); !gsi_end_p (gsi); gsi_prev (&gsi))
    {
      stmt = gsi_stmt (gsi);

      /* Ignore labels, returns, nops, clobbers and debug stmts.  */
      if (gimple_code (stmt) == GIMPLE_LABEL
	  || gimple_code (stmt) == GIMPLE_RETURN
	  || gimple_code (stmt) == GIMPLE_NOP
	  || gimple_code (stmt) == GIMPLE_PREDICT
	  || gimple_clobber_p (stmt)
	  || is_gimple_debug (stmt))
	continue;

      if (cfun->has_musttail
	  && sanitize_flags_p (SANITIZE_THREAD)
	  && gimple_call_builtin_p (stmt, BUILT_IN_TSAN_FUNC_EXIT)
	  && diag_musttail)
	{
	  if (retry_tsan_func_exit == 0)
	    retry_tsan_func_exit = -1;
	  else if (retry_tsan_func_exit == 1)
	    continue;
	}

      if (cfun->has_musttail
	  && sanitize_flags_p (SANITIZE_ADDRESS)
	  && asan_mark_p (stmt, ASAN_MARK_POISON)
	  && diag_musttail)
	continue;

      if (cfun->has_musttail
	  && diag_musttail
	  && (gimple_code (stmt) == GIMPLE_COND
	      || gimple_code (stmt) == GIMPLE_SWITCH))
	{
	  if (!seen_conds)
	    {
	      seen_conds = BITMAP_ALLOC (NULL);
	      free_seen_conds = true;
	      bitmap_set_bit (seen_conds, bb->index);
	    }
	  else if (!bitmap_set_bit (seen_conds, bb->index))
	    return;
	}

      /* Especially at -O0 with -fsanitize=address we can end up with
	 code like
	   _26 = foo (x_24(D)); [must tail call]
	   finally_tmp.3_27 = 0;
	   goto <bb 5>; [INV]

	   ...

	   <bb 5> :
	   # _6 = PHI <_26(3), _23(D)(4)>
	   # finally_tmp.3_8 = PHI <finally_tmp.3_27(3), finally_tmp.3_22(4)>
	   .ASAN_MARK (POISON, &c, 4);
	   if (finally_tmp.3_8 == 1)
	     goto <bb 7>; [INV]
	   else
	     goto <bb 6>; [INV]
	 When walking backwards, ESUCC is the edge we are coming from,
	 depending on its EDGE_TRUE_FLAG, comparison code
	 and value compared against try to find out through which edge
	 we need to go and which edge should be ignored.  The code handles
	 both INTEGER_CST PHI arguments and SSA_NAMEs set to constants
	 (for -O0 where those aren't propagated).  */
      if (cfun->has_musttail
	  && diag_musttail
	  && esucc
	  && gimple_code (stmt) == GIMPLE_COND
	  && TREE_CODE (gimple_cond_lhs (stmt)) == SSA_NAME
	  && TREE_CODE (gimple_cond_rhs (stmt)) == INTEGER_CST
	  && INTEGRAL_TYPE_P (TREE_TYPE (gimple_cond_lhs (stmt)))
	  && tree_int_cst_sgn (gimple_cond_rhs (stmt)) >= 0)
	{
	  tree lhs = gimple_cond_lhs (stmt);
	  tree_code ccode = gimple_cond_code (stmt);
	  tree rhsv = gimple_cond_rhs (stmt);
	  if ((esucc->flags & EDGE_FALSE_VALUE) != 0)
	    ccode = invert_tree_comparison (ccode, false);
	  if (!ignored_edges)
	    {
	      ignored_edges = new hash_set<edge>;
	      must_see_bbs = BITMAP_ALLOC (NULL);
	      delete_ignored_edges = true;
	    }
	  auto assign = dyn_cast<gassign *> (SSA_NAME_DEF_STMT (lhs));
	  if (assign && (gimple_assign_rhs_code (assign) == INTEGER_CST))
	    {
	      tree lhsv = gimple_assign_rhs1 (SSA_NAME_DEF_STMT (lhs));

	      if (const_binop (ccode, boolean_type_node, lhsv, rhsv)
		  == boolean_true_node)
		continue;
	    }
	  else if (gimple_code (SSA_NAME_DEF_STMT (lhs)) == GIMPLE_PHI)
	    {
	      gimple *phi = SSA_NAME_DEF_STMT (lhs);
	      basic_block pbb = gimple_bb (phi);
	      bitmap_set_bit (must_see_bbs, pbb->index);
	      edge_iterator ei;
	      FOR_EACH_EDGE (e, ei, pbb->preds)
		{
		  tree lhsv = gimple_phi_arg_def_from_edge (phi, e);
		  gassign *assign;
		  if (TREE_CODE (lhsv) == SSA_NAME
		      && (assign = dyn_cast<gassign *>
				   (SSA_NAME_DEF_STMT (lhsv)))
		      && (gimple_assign_rhs_code (assign) == INTEGER_CST))
		    lhsv = gimple_assign_rhs1 (assign);
		  if (TREE_CODE (lhsv) != INTEGER_CST
		      || const_binop (ccode, boolean_type_node,
				      lhsv, rhsv) != boolean_true_node)
		    ignored_edges->add (e);
		}
	      continue;
	    }
	}
      if (cfun->has_musttail
	  && diag_musttail
	  && esucc
	  && gimple_code (stmt) == GIMPLE_SWITCH
	  && (TREE_CODE (gimple_switch_index (as_a <gswitch *> (stmt)))
	      == SSA_NAME))
	{
	  gswitch *swtch = as_a <gswitch *> (stmt);
	  tree idx = gimple_switch_index (swtch);
	  if (!ignored_edges)
	    {
	      ignored_edges = new hash_set<edge>;
	      must_see_bbs = BITMAP_ALLOC (NULL);
	      delete_ignored_edges = true;
	    }
	  auto assign = dyn_cast<gassign *> (SSA_NAME_DEF_STMT (idx));
	  if (assign && (gimple_assign_rhs_code (assign) == INTEGER_CST))
	    {
	      tree val = gimple_assign_rhs1 (SSA_NAME_DEF_STMT (idx));
	      if (find_taken_edge_switch_expr (swtch, val) == esucc)
		continue;
	    }
	  else if (gimple_code (SSA_NAME_DEF_STMT (idx)) == GIMPLE_PHI)
	    {
	      gimple *phi = SSA_NAME_DEF_STMT (idx);
	      basic_block pbb = gimple_bb (phi);
	      bitmap_set_bit (must_see_bbs, pbb->index);
	      edge_iterator ei;
	      FOR_EACH_EDGE (e, ei, pbb->preds)
		{
		  tree val = gimple_phi_arg_def_from_edge (phi, e);
		  gassign *assign;
		  if (TREE_CODE (val) == SSA_NAME
		      && (assign = dyn_cast<gassign *>
				   (SSA_NAME_DEF_STMT (val)))
		      && (gimple_assign_rhs_code (assign) == INTEGER_CST))
		    val = gimple_assign_rhs1 (assign);
		  if (TREE_CODE (val) != INTEGER_CST
		      || find_taken_edge_switch_expr (swtch, val) != esucc)
		    ignored_edges->add (e);
		}
	      continue;
	    }
	}

      if (!last_stmt)
	last_stmt = stmt;
      /* Check for a call.  */
      if (is_gimple_call (stmt))
	{
	  call = as_a <gcall *> (stmt);
	  /* Handle only musttail calls when not optimizing.  */
	  if (only_musttail && !gimple_call_must_tail_p (call))
	    {
	    maybe_delete_ignored_edges:
	      if (delete_ignored_edges)
		{
		  delete ignored_edges;
		  BITMAP_FREE (must_see_bbs);
		}
	      if (free_seen_conds)
		BITMAP_FREE (seen_conds);
	      return;
	    }
	  if (bad_stmt)
	    {
	      maybe_error_musttail (call, _("memory reference or volatile "
					    "after call"), diag_musttail);
	      goto maybe_delete_ignored_edges;
	    }
	  ass_var = gimple_call_lhs (call);
	  break;
	}

      /* Allow simple copies between local variables, even if they're
	 aggregates.  */
      if (is_gimple_assign (stmt)
	  && auto_var_in_fn_p (gimple_assign_lhs (stmt), cfun->decl)
	  && auto_var_in_fn_p (gimple_assign_rhs1 (stmt), cfun->decl))
	continue;

      /* If the statement references memory or volatile operands, fail.  */
      if (gimple_references_memory_p (stmt)
	  || gimple_has_volatile_ops (stmt))
	{
	  if (dump_file)
	    {
	      fprintf (dump_file, "Cannot handle ");
	      print_gimple_stmt (dump_file, stmt, 0);
	    }
	  bad_stmt = true;
	  if (!cfun->has_musttail)
	    break;
	}
    }

  if (bad_stmt)
    goto maybe_delete_ignored_edges;

  if (gsi_end_p (gsi))
    {
      if (must_see_bbs)
	bitmap_clear_bit (must_see_bbs, bb->index);

      edge_iterator ei;
      /* Recurse to the predecessors.  */
      FOR_EACH_EDGE (e, ei, bb->preds)
	{
	  if (ignored_edges && ignored_edges->contains (e))
	    continue;
	  find_tail_calls (e->src, e, ret, only_musttail, opt_tailcalls,
			   diag_musttail, retry_tsan_func_exit, ignored_edges,
			   must_see_bbs, seen_conds);
	}

      goto maybe_delete_ignored_edges;
    }

  if (must_see_bbs && !bitmap_empty_p (must_see_bbs))
    goto maybe_delete_ignored_edges;

  if (delete_ignored_edges)
    {
      delete ignored_edges;
      BITMAP_FREE (must_see_bbs);
    }
  if (free_seen_conds)
    BITMAP_FREE (seen_conds);

  if (!suitable_for_tail_opt_p (call, diag_musttail))
    return;

  if (!suitable_for_tail_call_opt_p (call, diag_musttail))
    opt_tailcalls = false;

  /* ??? It is OK if the argument of a function is taken in some cases,
     but not in all cases.  See PR15387 and PR19616.  Revisit for 4.1.  */
  if (!diag_musttail || !gimple_call_must_tail_p (call))
    for (param = DECL_ARGUMENTS (current_function_decl);
	 param; param = DECL_CHAIN (param))
      if (TREE_ADDRESSABLE (param))
	{
	  maybe_error_musttail (call, _("address of caller arguments taken"),
				diag_musttail);
	  /* If current function has musttail calls, we can't disable tail
	     calls altogether for the whole caller, because those might be
	     actually fine.  So just punt if this exact call is not
	     a tail recursion.  */
	  if (cfun->has_musttail)
	    only_tailr = true;
	  else
	    opt_tailcalls = false;
	}

  /* If the LHS of our call is not just a simple register or local
     variable, we can't transform this into a tail or sibling call.
     This situation happens, in (e.g.) "*p = foo()" where foo returns a
     struct.  In this case we won't have a temporary here, but we need
     to carry out the side effect anyway, so tailcall is impossible.

     ??? In some situations (when the struct is returned in memory via
     invisible argument) we could deal with this, e.g. by passing 'p'
     itself as that argument to foo, but it's too early to do this here,
     and expand_call() will not handle it anyway.  If it ever can, then
     we need to revisit this here, to allow that situation.  */
  if (ass_var
      && !is_gimple_reg (ass_var)
      && !auto_var_in_fn_p (ass_var, cfun->decl))
    {
      maybe_error_musttail (call, _("return value in memory"), diag_musttail);
      return;
    }

  if (cfun->calls_setjmp)
    {
      maybe_error_musttail (call, _("caller uses setjmp"), diag_musttail);
      return;
    }

  /* If the call might throw an exception that wouldn't propagate out of
     cfun, we can't transform to a tail or sibling call (82081).  */
  if ((stmt_could_throw_p (cfun, stmt)
       && !stmt_can_throw_external (cfun, stmt)) || EDGE_COUNT (bb->succs) > 1)
  {
    if (stmt != last_stmt)
      {
	maybe_error_musttail (call, _("code between call and return"),
			      diag_musttail);
	return;
      }

    edge e;
    edge_iterator ei;
    FOR_EACH_EDGE (e, ei, bb->succs)
      if (e->flags & EDGE_EH)
	break;

    if (!e)
      {
	maybe_error_musttail (call, _("call may throw exception that does not "
				      "propagate"), diag_musttail);
	return;
      }

    if (diag_musttail && gimple_call_must_tail_p (call))
      eh_has_tsan_func_exit = 0;
    if (!gimple_call_must_tail_p (call)
	|| !empty_eh_cleanup (e->dest,
			      eh_has_tsan_func_exit
			      ? NULL : &eh_has_tsan_func_exit, 20)
	|| EDGE_COUNT (bb->succs) > 2)
      {
	maybe_error_musttail (call, _("call may throw exception caught "
				      "locally or perform cleanups"),
			      diag_musttail);
	return;
      }
  }

  /* If the function returns a value, then at present, the tail call
     must return the same type of value.  There is conceptually a copy
     between the object returned by the tail call candidate and the
     object returned by CFUN itself.

     This means that if we have:

	 lhs = f (&<retval>);    // f reads from <retval>
				 // (lhs is usually also <retval>)

     there is a copy between the temporary object returned by f and lhs,
     meaning that any use of <retval> in f occurs before the assignment
     to lhs begins.  Thus the <retval> that is live on entry to the call
     to f is really an independent local variable V that happens to be
     stored in the RESULT_DECL rather than a local VAR_DECL.

     Turning this into a tail call would remove the copy and make the
     lifetimes of the return value and V overlap.  The same applies to
     tail recursion, since if f can read from <retval>, we have to assume
     that CFUN might already have written to <retval> before the call.

     The problem doesn't apply when <retval> is passed by value, but that
     isn't a case we handle anyway.  */
  tree result_decl = DECL_RESULT (cfun->decl);
  if (result_decl
      && may_be_aliased (result_decl)
      && ref_maybe_used_by_stmt_p (call, result_decl, false))
    {
      maybe_error_musttail (call, _("return value used after call"),
			    diag_musttail);
      return;
    }

  /* We found the call, check whether it is suitable.  */
  tail_recursion = false;
  func = gimple_call_fndecl (call);
  if (func
      && !fndecl_built_in_p (func)
      && recursive_call_p (current_function_decl, func)
      && !only_musttail)
    {
      tree arg;

      for (param = DECL_ARGUMENTS (current_function_decl), idx = 0;
	   param && idx < gimple_call_num_args (call);
	   param = DECL_CHAIN (param), idx ++)
	{
	  arg = gimple_call_arg (call, idx);
	  if (param != arg)
	    {
	      /* Make sure there are no problems with copying.  The parameter
	         have a copyable type and the two arguments must have reasonably
	         equivalent types.  The latter requirement could be relaxed if
	         we emitted a suitable type conversion statement.  */
	      if (TREE_ADDRESSABLE (TREE_TYPE (param))
		  || !useless_type_conversion_p (TREE_TYPE (param),
					         TREE_TYPE (arg)))
		break;

	      if (is_gimple_reg_type (TREE_TYPE (param))
		  ? !is_gimple_reg (param)
		  : (!is_gimple_variable (param)
		     || TREE_THIS_VOLATILE (param)
		     || may_be_aliased (param)))
		break;
	    }
	  /* A parameter forwarded as itself doesn't get copied, so the next
	     activation shares its storage instead of having a copy of its own.
	     That can't be told apart unless the address of the parameter may
	     reach that activation, directly or through what the result of an
	     earlier call revealed.  A musttail call asks for the frame to be
	     reused regardless.  */
	  else if (may_be_aliased (param)
		   && !gimple_call_must_tail_p (call)
		   && (call_may_see_address_p (call, param)
		       || call_may_get_revealed_address_p (call, param)))
	    break;
	}
      if (idx == gimple_call_num_args (call) && !param)
	tail_recursion = true;
    }

  if (only_tailr && !tail_recursion)
    return;

  /* Compute live vars if not computed yet.  */
  if (live_vars == NULL)
    {
      unsigned int cnt = 0;
      FOR_EACH_LOCAL_DECL (cfun, idx, var)
	if (VAR_P (var)
	    && auto_var_in_fn_p (var, cfun->decl)
	    && may_be_aliased (var))
	  {
	    if (live_vars == NULL)
	      live_vars = new live_vars_map;
	    live_vars->put (DECL_UID (var), cnt++);
	  }
      if (live_vars)
	{
	  live_vars_cache = new live_vars_ssa_cache (cfun, live_vars);
	  live_vars_vec = compute_live_vars (cfun, live_vars, live_vars_cache);
	}
    }

  /* Determine a bitmap of variables which are still in scope after the
     call.  */
  bitmap local_live_vars = NULL;
  if (live_vars)
    local_live_vars = live_vars_at_stmt (live_vars_vec, live_vars, call,
					 live_vars_cache);

  /* Make sure the tail invocation of this function does not indirectly
     refer to local variables.  (Passing variables directly by value
     is OK.)  */
  FOR_EACH_LOCAL_DECL (cfun, idx, var)
    {
      /* A variable that's out of scope by the time of the call doesn't matter,
	 and that's far cheaper to find out than anything else here.  */
      if (TREE_CODE (var) != PARM_DECL
	  && auto_var_in_fn_p (var, cfun->decl)
	  && may_be_aliased (var)
	  && (!VAR_P (var)
	      || bitmap_bit_p (local_live_vars,
			       *live_vars->get (DECL_UID (var))))
	  && (ref_maybe_used_by_stmt_p (call, var, false)
	      || call_may_clobber_ref_p (call, var, false)
	      || call_may_see_address_p (call, var)
	      || call_may_get_revealed_address_p (call, var)))
	{
	  if (!VAR_P (var))
	    {
	      if (diag_musttail && gimple_call_must_tail_p (call))
		{
		  auto opt = OPT_Wmaybe_musttail_local_addr;
		  if (!warning_suppressed_p (call,
					     opt))
		    {
		      warning_at (gimple_location (call), opt,
				  "address of local variable can escape to "
				  "%<musttail%> call");
		      suppress_warning (call, opt);
		    }
		  continue;
		}
	      if (local_live_vars)
		BITMAP_FREE (local_live_vars);
	      maybe_error_musttail (call, _("call invocation refers to "
					    "locals"), diag_musttail);
	      return;
	    }
	  else
	    {
	      if (diag_musttail && gimple_call_must_tail_p (call))
		{
		  auto opt = OPT_Wmaybe_musttail_local_addr;
		  if (!warning_suppressed_p (call, opt))
		    {
		      if (!DECL_ARTIFICIAL (var) && DECL_NAME (var))
			warning_at (gimple_location (call), opt,
				    "address of automatic variable %qD "
				    "can escape to %<musttail%> call",
				    var);
		      else
			warning_at (gimple_location (call), opt,
				    "address of local variable can escape "
				    "to %<musttail%> call");
		      suppress_warning (call, opt);
		    }
		  continue;
		}
	      BITMAP_FREE (local_live_vars);
	      maybe_error_musttail (call, _("call invocation refers to "
					    "locals"), diag_musttail);
	      return;
	    }
	}
    }
  if (diag_musttail
      && gimple_call_must_tail_p (call)
      && !warning_suppressed_p (call, OPT_Wmaybe_musttail_local_addr))
    for (tree param = DECL_ARGUMENTS (current_function_decl);
	 param; param = DECL_CHAIN (param))
      if (may_be_aliased (param)
	  && (ref_maybe_used_by_stmt_p (call, param, false)
	      || call_may_clobber_ref_p (call, param, false)))
	{
	  auto opt = OPT_Wmaybe_musttail_local_addr;
	  warning_at (gimple_location (call), opt,
		      "address of parameter %qD can escape to "
		      "%<musttail%> call", param);
	  suppress_warning (call, opt);
	  break;
	}

  if (local_live_vars)
    BITMAP_FREE (local_live_vars);

  /* Now check the statements after the call.  None of them has virtual
     operands, so they may only depend on the call through its return
     value.  The return value should also be dependent on each of them,
     since we are running after dce.  */
  m = NULL_TREE;
  a = NULL_TREE;
  auto_bitmap to_move_defs;
  auto_vec<gimple *> to_move_stmts;
  bool is_noreturn = gimple_call_noreturn_p (call);
  auto_vec<edge> edges;

  abb = bb;
  agsi = gsi;
  while (!is_noreturn)
    {
      tree tmp_a = NULL_TREE;
      tree tmp_m = NULL_TREE;
      gsi_next (&agsi);

    new_bb:
      while (gsi_end_p (agsi))
	{
	  edge e = single_non_eh_succ_edge (abb);
	  ass_var = propagate_through_phis (ass_var, e);
	  if (!ass_var || ignored_edges)
	    edges.safe_push (e);
	  abb = e->dest;
	  agsi = gsi_start_bb (abb);
	}

      stmt = gsi_stmt (agsi);
      if (gimple_code (stmt) == GIMPLE_RETURN)
	break;

      if (gimple_code (stmt) == GIMPLE_LABEL
	  || gimple_code (stmt) == GIMPLE_NOP
	  || gimple_code (stmt) == GIMPLE_PREDICT
	  || gimple_clobber_p (stmt)
	  || is_gimple_debug (stmt))
	continue;

      if (cfun->has_musttail
	  && sanitize_flags_p (SANITIZE_THREAD)
	  && retry_tsan_func_exit == 1
	  && gimple_call_builtin_p (stmt, BUILT_IN_TSAN_FUNC_EXIT)
	  && !has_tsan_func_exit
	  && gimple_call_must_tail_p (call))
	{
	  has_tsan_func_exit = true;
	  continue;
	}

      if (cfun->has_musttail
	  && sanitize_flags_p (SANITIZE_ADDRESS)
	  && asan_mark_p (stmt, ASAN_MARK_POISON)
	  && diag_musttail)
	continue;

      /* See earlier comment on GIMPLE_CONDs.  Here we need to propagate
	 through on the forward walk, so based on the edges vector we've
	 walked through determine which edge to follow.  */
      if (ignored_edges)
	{
	  auto assign = dyn_cast<gassign *> (stmt);
	  if (assign
	      && gimple_assign_rhs_code (assign) == INTEGER_CST
	      && tree_int_cst_sgn (gimple_assign_rhs1 (assign)) >= 0)
	    {
	      use_operand_p use_p;
	      imm_use_iterator imm_iter;
	      bool bad_p = false;
	      FOR_EACH_IMM_USE_FAST (use_p, imm_iter,
				     gimple_assign_lhs (assign))
		{
		  gimple *use_stmt = USE_STMT (use_p);
		  if (is_gimple_debug (use_stmt)
		      || gimple_code (use_stmt) == GIMPLE_COND
		      || gimple_code (use_stmt) == GIMPLE_SWITCH)
		    continue;
		  if (gimple_code (use_stmt) == GIMPLE_PHI)
		    {
		      use_operand_p use_p2;
		      imm_use_iterator imm_iter2;
		      FOR_EACH_IMM_USE_FAST (use_p2, imm_iter2,
					     gimple_phi_result (use_stmt))
			{
			  gimple *use_stmt2 = USE_STMT (use_p2);
			  if (is_gimple_debug (use_stmt2)
			      || gimple_code (use_stmt2) == GIMPLE_COND
			      || gimple_code (use_stmt2) == GIMPLE_SWITCH)
			    continue;
			  bad_p = true;
			  break;
			}
		      if (bad_p)
			break;
		    }
		  else
		    {
		      bad_p = true;
		      break;
		    }
		}
	      if (!bad_p)
		continue;
	    }
	  if (gimple_code (stmt) == GIMPLE_COND
	      && TREE_CODE (gimple_cond_lhs (stmt)) == SSA_NAME
	      && TREE_CODE (gimple_cond_rhs (stmt)) == INTEGER_CST
	      && INTEGRAL_TYPE_P (TREE_TYPE (gimple_cond_lhs (stmt)))
	      && tree_int_cst_sgn (gimple_cond_rhs (stmt)) >= 0)
	    {
	      edge e = NULL, et, ef;
	      enum tree_code ccode = gimple_cond_code (stmt);
	      tree lhs = gimple_cond_lhs (stmt);
	      tree rhsv = gimple_cond_rhs (stmt);
	      extract_true_false_edges_from_block (gimple_bb (stmt), &et, &ef);
	      auto assign = dyn_cast<gassign *> (SSA_NAME_DEF_STMT (lhs));
	      if (assign && (gimple_assign_rhs_code (assign) == INTEGER_CST))
		{
		  tree lhsv = gimple_assign_rhs1 (SSA_NAME_DEF_STMT (lhs));
		  tree r = const_binop (ccode, boolean_type_node, lhsv, rhsv);
		  if (r == boolean_true_node)
		    e = et;
		  else if (r == boolean_false_node)
		    e = ef;
		}
	      else if (gimple_code (SSA_NAME_DEF_STMT (lhs)) == GIMPLE_PHI)
		{
		  gimple *phi = SSA_NAME_DEF_STMT (lhs);
		  basic_block pbb = gimple_bb (phi);
		  for (edge e2 : edges)
		    if (e2->dest == pbb)
		      {
			tree lhsv = gimple_phi_arg_def_from_edge (phi, e2);
			if (TREE_CODE (lhsv) == SSA_NAME)
			  if (auto *g
			      = safe_dyn_cast<gassign *>
				(SSA_NAME_DEF_STMT (lhsv)))
			    if (gimple_assign_rhs_code (g) == INTEGER_CST)
			      lhsv = gimple_assign_rhs1 (g);
			tree r = const_binop (ccode, boolean_type_node,
					      lhsv, rhsv);
			if (r == boolean_true_node)
			  e = et;
			else if (r == boolean_false_node)
			  e = ef;
			break;
		      }
		}
	      if (e)
		{
		  ass_var = propagate_through_phis (ass_var, e);
		  if (!ass_var || ignored_edges)
		    edges.safe_push (e);
		  abb = e->dest;
		  agsi = gsi_start_bb (abb);
		  goto new_bb;
		}
	    }
	  if (gimple_code (stmt) == GIMPLE_SWITCH
	      && (TREE_CODE (gimple_switch_index (as_a <gswitch *> (stmt)))
		  == SSA_NAME))
	    {
	      edge e = NULL;
	      gswitch *swtch = as_a <gswitch *> (stmt);
	      tree idx = gimple_switch_index (swtch);
	      auto assign = dyn_cast<gassign *> (SSA_NAME_DEF_STMT (idx));
	      if (assign
		  && (gimple_assign_rhs_code (assign) == INTEGER_CST))
		{
		  tree val = gimple_assign_rhs1 (SSA_NAME_DEF_STMT (idx));
		  e = find_taken_edge_switch_expr (swtch, val);
		}
	      else if (gimple_code (SSA_NAME_DEF_STMT (idx)) == GIMPLE_PHI)
		{
		  gimple *phi = SSA_NAME_DEF_STMT (idx);
		  basic_block pbb = gimple_bb (phi);
		  for (edge e2 : edges)
		    if (e2->dest == pbb)
		      {
			tree val = gimple_phi_arg_def_from_edge (phi, e2);
			if (TREE_CODE (val) == SSA_NAME)
			  if (auto *g
			      = safe_dyn_cast<gassign *>
				(SSA_NAME_DEF_STMT (val)))
			    if (gimple_assign_rhs_code (g) == INTEGER_CST)
			      val = gimple_assign_rhs1 (g);
			if (TREE_CODE (val) == INTEGER_CST)
			  e = find_taken_edge_switch_expr (swtch, val);
			break;
		      }
		}
	      if (e)
		{
		  ass_var = propagate_through_phis (ass_var, e);
		  if (!ass_var || ignored_edges)
		    edges.safe_push (e);
		  abb = e->dest;
		  agsi = gsi_start_bb (abb);
		  goto new_bb;
		}
	    }
	}

      if (gimple_code (stmt) != GIMPLE_ASSIGN)
	{
	  maybe_error_musttail (call, _("unhandled code after call"),
				diag_musttail);
	  return;
	}

      /* This is a gimple assign. */
      par ret = process_assignment (as_a <gassign *> (stmt), gsi,
				    &tmp_m, &tmp_a, &ass_var, to_move_defs);
      if (ret == FAIL || (ret == TRY_MOVE && !tail_recursion))
	{
	  maybe_error_musttail (call, _("return value changed after call"),
				diag_musttail);
	  return;
	}
      else if (ret == TRY_MOVE)
	{
	  /* Do not deal with checking dominance, the real fix is to
	     do path isolation for the transform phase anyway, removing
	     the need to compute the accumulators with new stmts.  */
	  if (abb != bb)
	    return;
	  /* Moving the statement before the call would execute it ahead of
	     call side effects that may prevent it from being reached.  */
	  if (gimple_could_trap_p (stmt))
	    return;
	  /* The move rewrites undefined overflow away for scalars only, so
	     vector and complex arithmetic that doesn't wrap has to stay.  */
	  tree type = TREE_TYPE (gimple_assign_lhs (stmt));
	  if (ANY_INTEGRAL_TYPE_P (type)
	      && !INTEGRAL_TYPE_P (type)
	      && TYPE_OVERFLOW_UNDEFINED (type)
	      && arith_code_with_undefined_signed_overflow
		   (gimple_assign_rhs_code (stmt)))
	    return;
	  for (unsigned opno = 1; opno < gimple_num_ops (stmt); ++opno)
	    {
	      tree op = gimple_op (stmt, opno);
	      if (independent_of_stmt_p (op, stmt, gsi, to_move_defs) != op)
		return;
	    }
	  bitmap_set_bit (to_move_defs,
			  SSA_NAME_VERSION (gimple_assign_lhs (stmt)));
	  to_move_stmts.safe_push (stmt);
	  continue;
	}

      if (tmp_a)
	{
	  tree type = TREE_TYPE (tmp_a);
	  if (a)
	    a = fold_build2 (PLUS_EXPR, type, fold_convert (type, a), tmp_a);
	  else
	    a = tmp_a;
	}
      if (tmp_m)
	{
	  tree type = TREE_TYPE (tmp_m);
	  if (m)
	    m = fold_build2 (MULT_EXPR, type, fold_convert (type, m), tmp_m);
	  else
	    m = tmp_m;

	  if (a)
	    a = fold_build2 (MULT_EXPR, type, fold_convert (type, a), tmp_m);
	}
    }

  /* See if this is a tail call we can handle.  */
  if (is_noreturn)
    {
      if (gimple_call_internal_p (call))
	{
	  maybe_error_musttail (call, _("internal call"), diag_musttail);
	  return;
	}
      tree rettype = TREE_TYPE (TREE_TYPE (current_function_decl));
      tree calltype = TREE_TYPE (gimple_call_fntype (call));
      if (!VOID_TYPE_P (rettype)
	  && !useless_type_conversion_p (rettype, calltype))
	{
	  maybe_error_musttail (call, _("call and return value are different"),
				diag_musttail);
	  return;
	}
      ret_var = NULL_TREE;
    }
  else
    ret_var = gimple_return_retval (as_a <greturn *> (stmt));

  /* We may proceed if there either is no return value, or the return value
     is identical to the call's return or if the return decl is an empty type
     variable and the call's return was not assigned. */
  if (ret_var
      && (ret_var != ass_var
	  && !(is_empty_type (TREE_TYPE (ret_var)) && !ass_var)))
    {
      bool ok = false;
      value_range val;
      if (ass_var == NULL_TREE && !tail_recursion)
	{
	  tree other_value = NULL_TREE;
	  /* If we have a function call that we know the return value is the same
	     as the argument, try the argument too. */
	  int flags = gimple_call_return_flags (call);
	  if ((flags & ERF_RETURNS_ARG) != 0
	      && (flags & ERF_RETURN_ARG_MASK) < gimple_call_num_args (call))
	    {
	      tree arg = gimple_call_arg (call, flags & ERF_RETURN_ARG_MASK);
	      if (useless_type_conversion_p (TREE_TYPE (ret_var), TREE_TYPE (arg) ))
		other_value = arg;
	    }
	  /* If IPA-VRP proves called function always returns a singleton range,
	     the return value is replaced by the only value in that range.
	     For tail call purposes, pretend such replacement didn't happen.  */
	  else if (tree type = gimple_range_type (call))
	    if (tree callee = gimple_call_fndecl (call))
	      {
		tree valr;
		if ((INTEGRAL_TYPE_P (type)
		     || SCALAR_FLOAT_TYPE_P (type)
		     || POINTER_TYPE_P (type))
		    && useless_type_conversion_p (TREE_TYPE (TREE_TYPE (callee)),
					      type)
		    && useless_type_conversion_p (TREE_TYPE (ret_var), type)
		    && ipa_return_value_range (val, callee)
		    && val.singleton_p (&valr))
		  other_value = valr;
	      }

	  if (other_value)
	    {
	      tree rv = ret_var;
	      unsigned int i = edges.length ();
	      /* If ret_var is equal to other_value, we can tail optimize.  */
	      if (operand_equal_p (ret_var, other_value, 0))
		ok = true;
	      else
		/* Otherwise, if ret_var is a PHI result, try to find out
		   if other_value isn't propagated through PHIs on the path from
		   call's bb to SSA_NAME_DEF_STMT (ret_var)'s bb.  */
		while (TREE_CODE (rv) == SSA_NAME
		      && gimple_code (SSA_NAME_DEF_STMT (rv)) == GIMPLE_PHI)
		  {
		    tree nrv = NULL_TREE;
		    gimple *g = SSA_NAME_DEF_STMT (rv);
		    for (; i; --i)
		      {
			if (edges[i - 1]->dest == gimple_bb (g))
			  {
			    nrv = gimple_phi_arg_def_from_edge (g,
								edges[i - 1]);
			    --i;
			    break;
			  }
		      }
		    if (nrv == NULL_TREE)
		      break;
		    if (operand_equal_p (nrv, other_value, 0))
		      {
			ok = true;
			break;
		      }
		      rv = nrv;
		  }
	  }
	}
      if (!ok)
	{
	  maybe_error_musttail (call, _("call and return value are different"),
				diag_musttail);
	  return;
	}
    }

  /* If this is not a tail recursive call, we cannot handle addends or
     multiplicands.  */
  if (!tail_recursion && (m || a))
    {
      maybe_error_musttail (call, _("operations after non tail recursive "
				    "call"), diag_musttail);
      return;
    }

  /* For pointers only allow additions.  */
  if (m && POINTER_TYPE_P (TREE_TYPE (DECL_RESULT (current_function_decl))))
    {
      maybe_error_musttail (call, _("tail recursion with pointers can only "
				    "use additions"), diag_musttail);
      return;
    }

  if (eh_has_tsan_func_exit != -1
      && eh_has_tsan_func_exit != has_tsan_func_exit)
    {
      if (eh_has_tsan_func_exit)
	maybe_error_musttail (call, _("call may throw exception caught "
				      "locally or perform cleanups"),
			      diag_musttail);
      else
	maybe_error_musttail (call, _("exception cleanups omit "
				      "__tsan_func_exit call"), diag_musttail);
      return;
    }

  /* Move queued defs.  */
  if (tail_recursion)
    {
      unsigned i;
      FOR_EACH_VEC_ELT (to_move_stmts, i, stmt)
	{
	  gimple_stmt_iterator mgsi = gsi_for_stmt (stmt);
	  gsi_move_before (&mgsi, &gsi);
	  /* The original program doesn't reach STMT if the call doesn't return,
	     so STMT can't be allowed to introduce undefined overflow here.  */
	  if (gimple_needing_rewrite_undefined (stmt))
	    {
	      mgsi = gsi_for_stmt (stmt);
	      rewrite_to_defined_unconditional (&mgsi);
	    }
	}
      if (!tailr_arg_needs_copy)
	tailr_arg_needs_copy = BITMAP_ALLOC (NULL);
      for (param = DECL_ARGUMENTS (current_function_decl), idx = 0;
	   param;
	   param = DECL_CHAIN (param), idx++)
	{
	  tree ddef, arg = gimple_call_arg (call, idx);
	  if (!is_gimple_reg (param)
	      || ((ddef = ssa_default_def (cfun, param))
		  && arg != ddef))
	    bitmap_set_bit (tailr_arg_needs_copy, idx);
	}
    }

  nw = XNEW (struct tailcall);

  nw->call_gsi = gsi;

  nw->tail_recursion = tail_recursion;
  nw->has_tsan_func_exit = has_tsan_func_exit;

  nw->mult = m;
  nw->add = a;

  nw->next = *ret;
  *ret = nw;
}

/* Helper to insert PHI_ARGH to the phi of VAR in the destination of edge E.  */

static void
add_successor_phi_arg (edge e, tree var, tree phi_arg)
{
  gphi_iterator gsi;

  for (gsi = gsi_start_phis (e->dest); !gsi_end_p (gsi); gsi_next (&gsi))
    if (PHI_RESULT (gsi.phi ()) == var)
      break;

  gcc_assert (!gsi_end_p (gsi));
  add_phi_arg (gsi.phi (), phi_arg, e, UNKNOWN_LOCATION);
}

/* Creates a GIMPLE statement which computes the operation specified by
   CODE, ACC and OP1 to a new variable with name LABEL and inserts the
   statement in the position specified by GSI.  Returns the
   tree node of the statement's result.  */

static tree
adjust_return_value_with_ops (enum tree_code code, const char *label,
			      tree acc, tree op1, gimple_stmt_iterator gsi)
{

  tree ret_type = TREE_TYPE (DECL_RESULT (current_function_decl));
  tree res_type = POINTER_TYPE_P (ret_type) ? ret_type : TREE_TYPE (acc);
  tree result = make_temp_ssa_name (res_type, NULL, label);
  gassign *stmt;

  if (POINTER_TYPE_P (ret_type))
    {
      gcc_assert (code == PLUS_EXPR && TREE_TYPE (acc) == sizetype);
      code = POINTER_PLUS_EXPR;
    }
  if (types_compatible_p (TREE_TYPE (acc), TREE_TYPE (op1))
      && code != POINTER_PLUS_EXPR)
    stmt = gimple_build_assign (result, code, acc, op1);
  else
    {
      tree tem;
      if (code == POINTER_PLUS_EXPR)
	tem = fold_build2 (code, TREE_TYPE (op1), op1, acc);
      else
	tem = fold_build2 (code, res_type, acc, fold_convert (res_type, op1));
      tree rhs = fold_convert (res_type, tem);
      rhs = force_gimple_operand_gsi (&gsi, rhs,
				      false, NULL, true, GSI_SAME_STMT);
      stmt = gimple_build_assign (result, rhs);
    }

  gsi_insert_before (&gsi, stmt, GSI_NEW_STMT);
  return result;
}

/* Creates a new GIMPLE statement that adjusts the value of accumulator ACC by
   the computation specified by CODE and OP1 and insert the statement
   at the position specified by GSI as a new statement.  Returns new SSA name
   of updated accumulator.  */

static tree
update_accumulator_with_ops (enum tree_code code, tree acc, tree op1,
			     gimple_stmt_iterator gsi)
{
  tree var = copy_ssa_name (acc);
  gassign *stmt = gimple_build_assign (var, code, acc, op1);
  gsi_insert_after (&gsi, stmt, GSI_NEW_STMT);
  return var;
}

/* Adjust the accumulator values according to A and M after GSI, and update
   the phi nodes on edge BACK.  */

static void
adjust_accumulator_values (gimple_stmt_iterator gsi, tree m, tree a, edge back)
{
  tree var, a_acc_arg, m_acc_arg;

  if (m)
    m = force_gimple_operand_gsi (&gsi, m, true, NULL, true, GSI_SAME_STMT);
  if (a)
    a = force_gimple_operand_gsi (&gsi, a, true, NULL, true, GSI_SAME_STMT);

  a_acc_arg = a_acc;
  m_acc_arg = m_acc;
  if (a)
    {
      if (m_acc)
	{
	  if (integer_onep (a))
	    var = m_acc;
	  else
	    var = adjust_return_value_with_ops (MULT_EXPR, "acc_tmp", m_acc,
						a, gsi);
	}
      else
	var = a;

      a_acc_arg = update_accumulator_with_ops (PLUS_EXPR, a_acc, var, gsi);
    }

  if (m)
    m_acc_arg = update_accumulator_with_ops (MULT_EXPR, m_acc, m, gsi);

  if (a_acc)
    add_successor_phi_arg (back, a_acc, a_acc_arg);

  if (m_acc)
    add_successor_phi_arg (back, m_acc, m_acc_arg);
}

/* Adjust value of the return at the end of BB according to M and A
   accumulators.  */

static void
adjust_return_value (basic_block bb, tree m, tree a)
{
  tree retval;
  greturn *ret_stmt = as_a <greturn *> (gimple_seq_last_stmt (bb_seq (bb)));
  gimple_stmt_iterator gsi = gsi_last_bb (bb);

  gcc_assert (gimple_code (ret_stmt) == GIMPLE_RETURN);

  retval = gimple_return_retval (ret_stmt);
  if (!retval || retval == error_mark_node)
    return;

  if (m)
    retval = adjust_return_value_with_ops (MULT_EXPR, "mul_tmp", m_acc, retval,
					   gsi);
  if (a)
    retval = adjust_return_value_with_ops (PLUS_EXPR, "acc_tmp", a_acc, retval,
					   gsi);
  /* The accumulators can be in a different type than the function's result.  */
  tree ret_type = TREE_TYPE (DECL_RESULT (current_function_decl));
  retval = force_gimple_operand_gsi (&gsi, fold_convert (ret_type, retval),
				     true, NULL, true, GSI_SAME_STMT);
  gimple_return_set_retval (ret_stmt, retval);
  update_stmt (ret_stmt);
}

/* Subtract COUNT and FREQUENCY from the basic block and it's
   outgoing edge.  */
static void
decrease_profile (basic_block bb, profile_count count)
{
  bb->count = bb->count - count;
}

/* Eliminates tail call described by T.  TMP_VARS is a list of
   temporary variables used to copy the function arguments.
   Allocates *NEW_LOOP if not already done and initializes it.  */

static void
eliminate_tail_call (struct tailcall *t, class loop *&new_loop)
{
  tree param, rslt;
  gimple *stmt, *call;
  tree arg;
  size_t idx;
  basic_block bb, first;
  edge e;
  gphi *phi;
  gphi_iterator gpi;
  gimple_stmt_iterator gsi;
  gimple *orig_stmt;

  stmt = orig_stmt = gsi_stmt (t->call_gsi);
  bb = gsi_bb (t->call_gsi);

  if (dump_file && (dump_flags & TDF_DETAILS))
    {
      fprintf (dump_file, "Eliminated tail recursion in bb %d : ",
	       bb->index);
      print_gimple_stmt (dump_file, stmt, 0, TDF_SLIM);
      fprintf (dump_file, "\n");
    }

  gcc_assert (is_gimple_call (stmt));

  first = single_succ (ENTRY_BLOCK_PTR_FOR_FN (cfun));

  /* Remove the code after call_gsi that will become unreachable.  The
     possibly unreachable code in other blocks is removed later in
     cfg cleanup.  */
  gsi = t->call_gsi;
  gimple_stmt_iterator gsi2 = gsi_last_bb (gimple_bb (gsi_stmt (gsi)));
  while (gsi_stmt (gsi2) != gsi_stmt (gsi))
    {
      gimple *t = gsi_stmt (gsi2);
      /* Do not remove the return statement, so that redirect_edge_and_branch
	 sees how the block ends.  */
      if (gimple_code (t) != GIMPLE_RETURN)
	{
	  gimple_stmt_iterator gsi3 = gsi2;
	  gsi_prev (&gsi2);
	  gsi_remove (&gsi3, true);
	  release_defs (t);
	}
      else
	gsi_prev (&gsi2);
    }

  if (gimple_call_noreturn_p (as_a <gcall *> (stmt)))
    {
      e = make_edge (gsi_bb (t->call_gsi), first, EDGE_FALLTHRU);
      e->probability = profile_probability::always ();
    }
  else
    {
      /* Number of executions of function has reduced by the tailcall.  */
      e = single_non_eh_succ_edge (gsi_bb (t->call_gsi));

      profile_count count = e->count ();

      /* When profile is inconsistent and the recursion edge is more frequent
	 than number of executions of functions, scale it down, so we do not
	 end up with 0 executions of entry block.  */
      if (count >= ENTRY_BLOCK_PTR_FOR_FN (cfun)->count)
	count = ENTRY_BLOCK_PTR_FOR_FN (cfun)->count.apply_scale (7, 8);
      decrease_profile (EXIT_BLOCK_PTR_FOR_FN (cfun), count);
      decrease_profile (ENTRY_BLOCK_PTR_FOR_FN (cfun), count);
      if (e->dest != EXIT_BLOCK_PTR_FOR_FN (cfun))
	decrease_profile (e->dest, count);

      /* Replace the call by a jump to the start of function.  */
      e = redirect_edge_and_branch (e, first);
    }
  gcc_assert (e);
  PENDING_STMT (e) = NULL;

  /* Add the new loop.  */
  if (!new_loop)
    {
      new_loop = alloc_loop ();
      new_loop->header = first;
      new_loop->finite_p = true;
    }
  else
    gcc_assert (new_loop->header == first);

  /* Add phi node entries for arguments.  The ordering of the phi nodes should
     be the same as the ordering of the arguments.  */
  auto_vec<tree> copies;
  for (param = DECL_ARGUMENTS (current_function_decl),
	 idx = 0, gpi = gsi_start_phis (first);
       param;
       param = DECL_CHAIN (param), idx++)
    {
      if (!bitmap_bit_p (tailr_arg_needs_copy, idx))
	continue;

      if (!is_gimple_reg_type (TREE_TYPE (param)))
	{
	  if (param == gimple_call_arg (stmt, idx))
	    continue;
	  /* The next iteration's argument gets stored into param's memory, so
	     param cannot stay TREE_READONLY.  IPA-CP and the inliner take that
	     flag to mean param holds its incoming value for the whole
	     function, and they don't look for stores to it.  */
	  TREE_READONLY (param) = 0;
	  /* First check if param isn't used by any of the following
	     call arguments.  If it is, we need to copy first to
	     a temporary and only after doing all the assignments copy it
	     to param.  */
	  size_t idx2 = idx + 1;
	  tree param2 = DECL_CHAIN (param);
	  for (; param2; param2 = DECL_CHAIN (param2), idx2++)
	    if (!is_gimple_reg_type (TREE_TYPE (param)))
	      {
		tree base = get_base_address (gimple_call_arg (stmt, idx2));
		if (base == param)
		  break;
	      }
	  tree tmp = param;
	  if (param2)
	    {
	      tmp = create_tmp_var (TREE_TYPE (param));
	      copies.safe_push (param);
	      copies.safe_push (tmp);
	    }
	  gimple *g = gimple_build_assign (tmp, gimple_call_arg (stmt, idx));
	  gsi_insert_before (&t->call_gsi, g, GSI_SAME_STMT);
	  continue;
	}

      arg = gimple_call_arg (stmt, idx);
      phi = gpi.phi ();
      gcc_assert (param == SSA_NAME_VAR (PHI_RESULT (phi)));

      add_phi_arg (phi, arg, e, gimple_location (stmt));
      gsi_next (&gpi);
    }
  for (unsigned i = 0; i < copies.length (); i += 2)
    {
      gimple *g = gimple_build_assign (copies[i], copies[i + 1]);
      gsi_insert_before (&t->call_gsi, g, GSI_SAME_STMT);
    }

  /* Update the values of accumulators.  */
  adjust_accumulator_values (t->call_gsi, t->mult, t->add, e);

  call = gsi_stmt (t->call_gsi);
  rslt = gimple_call_lhs (call);
  if (rslt != NULL_TREE && TREE_CODE (rslt) == SSA_NAME)
    {
      /* Result of the call will no longer be defined.  So adjust the
	 SSA_NAME_DEF_STMT accordingly.  */
      SSA_NAME_DEF_STMT (rslt) = gimple_build_nop ();
    }

  gsi_remove (&t->call_gsi, true);
  release_defs (call);
}

/* Optimizes the tailcall described by T.  If OPT_TAILCALLS is true, also
   mark the tailcalls for the sibcall optimization.  */

static bool
optimize_tail_call (struct tailcall *t, bool opt_tailcalls,
		    class loop *&new_loop)
{
  if (t->has_tsan_func_exit && (t->tail_recursion || opt_tailcalls))
    {
      tree builtin_decl = builtin_decl_implicit (BUILT_IN_TSAN_FUNC_EXIT);
      gimple *g = gimple_build_call (builtin_decl, 0);
      gimple_set_location (g, cfun->function_end_locus);
      gsi_insert_before (&t->call_gsi, g, GSI_SAME_STMT);
    }

  if (t->tail_recursion)
    {
      eliminate_tail_call (t, new_loop);
      return true;
    }

  if (opt_tailcalls)
    {
      gcall *stmt = as_a <gcall *> (gsi_stmt (t->call_gsi));

      gimple_call_set_tail (stmt, true);
      cfun->tail_call_marked = true;
      if (dump_file && (dump_flags & TDF_DETAILS))
        {
	  fprintf (dump_file, "Found tail call ");
	  print_gimple_stmt (dump_file, stmt, 0, dump_flags);
	  fprintf (dump_file, " in bb %i\n", (gsi_bb (t->call_gsi))->index);
	}
      return t->has_tsan_func_exit;
    }

  return false;
}

/* Creates a tail-call accumulator of the same type as the return type of the
   current function.  LABEL is the name used to creating the temporary
   variable for the accumulator.  The accumulator will be inserted in the
   phis of a basic block BB with single predecessor with an initial value
   INIT, which is in the accumulator type.  */

static tree
create_tailcall_accumulator (const char *label, basic_block bb, tree init)
{
  tree tmp = make_temp_ssa_name (tailcall_accumulator_type (), NULL, label);
  gphi *phi;

  phi = create_phi_node (tmp, bb);
  add_phi_arg (phi, init, single_pred_edge (bb),
	       UNKNOWN_LOCATION);
  return PHI_RESULT (phi);
}

/* Optimizes tail calls in the function, turning the tail recursion
   into iteration.  When ONLY_MUSTTAIL is true only optimize musttail
   marked calls.  When DIAG_MUSTTAIL, diagnose if musttail calls can't
   be tail call optimized.  */

static unsigned int
tree_optimize_tail_calls_1 (bool opt_tailcalls, bool only_musttail,
			    bool diag_musttail)
{
  edge e;
  bool phis_constructed = false;
  struct tailcall *tailcalls = NULL, *act, *next;
  bool changed = false;
  basic_block first = single_succ (ENTRY_BLOCK_PTR_FOR_FN (cfun));
  tree param;
  edge_iterator ei;

  FOR_EACH_EDGE (e, ei, EXIT_BLOCK_PTR_FOR_FN (cfun)->preds)
    {
      /* Only traverse the normal exits, i.e. those that end with return
	 statement.  */
      if (safe_is_a <greturn *> (*gsi_last_bb (e->src)))
	{
	  int retry_tsan_func_exit = 0;
	  find_tail_calls (e->src, e, &tailcalls, only_musttail, opt_tailcalls,
			   diag_musttail, retry_tsan_func_exit, NULL, NULL,
			   NULL);
	  if (retry_tsan_func_exit == -1)
	    {
	      retry_tsan_func_exit = 1;
	      find_tail_calls (e->src, e, &tailcalls, only_musttail,
			       opt_tailcalls, diag_musttail,
			       retry_tsan_func_exit, NULL, NULL, NULL);
	    }
	}
    }
  if (cfun->has_musttail && diag_musttail)
    {
      basic_block bb;
      int retry_tsan_func_exit = 0;
      FOR_EACH_BB_FN (bb, cfun)
	if (EDGE_COUNT (bb->succs) == 0
	    || (single_succ_p (bb)
		&& (single_succ_edge (bb)->flags & EDGE_EH)))
	  if (gimple *c = last_nondebug_stmt (bb))
	    if (is_gimple_call (c)
		&& gimple_call_must_tail_p (as_a <gcall *> (c))
		&& gimple_call_noreturn_p (as_a <gcall *> (c)))
	      find_tail_calls (bb, NULL, &tailcalls, only_musttail,
			       opt_tailcalls, diag_musttail,
			       retry_tsan_func_exit, NULL, NULL, NULL);
    }

  if (live_vars)
    {
      destroy_live_vars (live_vars_vec);
      delete live_vars_cache;
      live_vars_cache = NULL;
      delete live_vars;
      live_vars = NULL;
    }
  BITMAP_FREE (exposed_vars);
  BITMAP_FREE (revealed_vars);
  BITMAP_FREE (revealed_results);
  BITMAP_FREE (revealed_names);
  if (revealed_frontiers)
    {
      basic_block bb;
      FOR_EACH_BB_FN (bb, cfun)
	bitmap_clear (&revealed_frontiers[bb->index]);
      XDELETEVEC (revealed_frontiers);
      revealed_frontiers = NULL;
    }
  revealed_names_call = NULL;
  revealed_names_any_call = false;
  revealed_names_runs = 0;
  revealed_names_branch = false;

  if (cfun->has_musttail)
    {
      /* We can't mix non-recursive must tail calls with tail recursive
	 calls which require accumulators, because in that case we have to
	 emit code in between the musttail calls and return, which prevent
	 calling them as tail calls.  So, in that case give up on the
	 tail recursion.  */
      for (act = tailcalls; act; act = act->next)
	if (!act->tail_recursion)
	  {
	    gcall *call = as_a <gcall *> (gsi_stmt (act->call_gsi));
	    if (gimple_call_must_tail_p (call))
	      break;
	  }
      if (act)
	for (struct tailcall **p = &tailcalls; *p; )
	  {
	    if ((*p)->tail_recursion && ((*p)->add || (*p)->mult))
	      {
		struct tailcall *a = *p;
		*p = (*p)->next;
		gcall *call = as_a <gcall *> (gsi_stmt (a->call_gsi));
		maybe_error_musttail (call, _("tail recursion with "
					      "accumulation mixed with "
					      "musttail non-recursive call"),
				      diag_musttail);
		free (a);
	      }
	    else
	      p = &(*p)->next;
	  }
    }
  /* Construct the phi nodes and accumulators if necessary.  */
  a_acc = m_acc = NULL_TREE;
  for (act = tailcalls; act; act = act->next)
    {
      if (!act->tail_recursion)
	continue;

      if (!phis_constructed)
	{
	  /* Ensure that there is only one predecessor of the block
	     or if there are existing degenerate PHI nodes.  */
	  if (!single_pred_p (first)
	      || !gimple_seq_empty_p (phi_nodes (first)))
	    first
	      = split_edge (single_succ_edge (ENTRY_BLOCK_PTR_FOR_FN (cfun)));

	  /* Copy the args if needed.  */
	  unsigned idx;
	  for (param = DECL_ARGUMENTS (current_function_decl), idx = 0;
	       param;
	       param = DECL_CHAIN (param), idx++)
	    if (bitmap_bit_p (tailr_arg_needs_copy, idx))
	      {
		if (!is_gimple_reg_type (TREE_TYPE (param)))
		  continue;
		tree name = ssa_default_def (cfun, param);
		tree new_name = make_ssa_name (param, SSA_NAME_DEF_STMT (name));
		gphi *phi;

		set_ssa_default_def (cfun, param, new_name);
		phi = create_phi_node (name, first);
		add_phi_arg (phi, new_name, single_pred_edge (first),
			     EXPR_LOCATION (param));
	      }
	  phis_constructed = true;
	}
      tree acc_type = tailcall_accumulator_type ();

      if (act->add && !a_acc)
	a_acc = create_tailcall_accumulator ("add_acc", first,
					     build_zero_cst (acc_type));

      if (act->mult && !m_acc)
	m_acc = create_tailcall_accumulator ("mult_acc", first,
					     build_one_cst (acc_type));
    }

  if (a_acc || m_acc)
    {
      /* When the tail call elimination using accumulators is performed,
	 statements adding the accumulated value are inserted at all exits.
	 This turns all other tail calls to non-tail ones.  */
      opt_tailcalls = false;
    }

  class loop *new_loop = NULL;
  for (; tailcalls; tailcalls = next)
    {
      next = tailcalls->next;
      changed |= optimize_tail_call (tailcalls, opt_tailcalls, new_loop);
      free (tailcalls);
    }
  if (new_loop)
    add_loop (new_loop, loops_for_fn (cfun)->tree_root);

  if (a_acc || m_acc)
    {
      /* Modify the remaining return statements.  */
      FOR_EACH_EDGE (e, ei, EXIT_BLOCK_PTR_FOR_FN (cfun)->preds)
	{
	  if (safe_is_a <greturn *> (*gsi_last_bb (e->src)))
	    adjust_return_value (e->src, m_acc, a_acc);
	}
    }

  if (changed)
    free_dominance_info (CDI_DOMINATORS);

  /* Add phi nodes for the virtual operands defined in the function to the
     header of the loop created by tail recursion elimination.  Do so
     by triggering the SSA renamer.  */
  if (phis_constructed)
    mark_virtual_operands_for_renaming (cfun);

  if (tailr_arg_needs_copy)
    BITMAP_FREE (tailr_arg_needs_copy);

  if (diag_musttail)
    cfun->has_musttail = false;

  if (changed)
    return TODO_cleanup_cfg | TODO_update_ssa_only_virtuals;
  return 0;
}

static bool
gate_tail_calls (void)
{
  return flag_optimize_sibling_calls != 0 && dbg_cnt (tail_call);
}

static unsigned int
execute_tail_calls (void)
{
  return tree_optimize_tail_calls_1 (true, false, true);
}

namespace {

const pass_data pass_data_tail_recursion =
{
  GIMPLE_PASS, /* type */
  "tailr", /* name */
  OPTGROUP_NONE, /* optinfo_flags */
  TV_NONE, /* tv_id */
  ( PROP_cfg | PROP_ssa ), /* properties_required */
  0, /* properties_provided */
  0, /* properties_destroyed */
  0, /* todo_flags_start */
  0, /* todo_flags_finish */
};

class pass_tail_recursion : public gimple_opt_pass
{
public:
  pass_tail_recursion (gcc::context *ctxt)
    : gimple_opt_pass (pass_data_tail_recursion, ctxt)
  {}

  /* opt_pass methods: */
  opt_pass * clone () final override
  {
    return new pass_tail_recursion (m_ctxt);
  }
  bool gate (function *) final override { return gate_tail_calls (); }
  unsigned int execute (function *) final override
    {
      return tree_optimize_tail_calls_1 (false, false, false);
    }

}; // class pass_tail_recursion

} // anon namespace

gimple_opt_pass *
make_pass_tail_recursion (gcc::context *ctxt)
{
  return new pass_tail_recursion (ctxt);
}

namespace {

const pass_data pass_data_tail_calls =
{
  GIMPLE_PASS, /* type */
  "tailc", /* name */
  OPTGROUP_NONE, /* optinfo_flags */
  TV_NONE, /* tv_id */
  ( PROP_cfg | PROP_ssa ), /* properties_required */
  0, /* properties_provided */
  0, /* properties_destroyed */
  0, /* todo_flags_start */
  0, /* todo_flags_finish */
};

class pass_tail_calls : public gimple_opt_pass
{
public:
  pass_tail_calls (gcc::context *ctxt)
    : gimple_opt_pass (pass_data_tail_calls, ctxt)
  {}

  /* opt_pass methods: */
  bool gate (function *) final override { return gate_tail_calls (); }
  unsigned int execute (function *) final override
  {
    return execute_tail_calls ();
  }

}; // class pass_tail_calls

} // anon namespace

gimple_opt_pass *
make_pass_tail_calls (gcc::context *ctxt)
{
  return new pass_tail_calls (ctxt);
}

namespace {

const pass_data pass_data_musttail =
{
  GIMPLE_PASS, /* type */
  "musttail", /* name */
  OPTGROUP_NONE, /* optinfo_flags */
  TV_NONE, /* tv_id */
  ( PROP_cfg | PROP_ssa ), /* properties_required */
  0, /* properties_provided */
  0, /* properties_destroyed */
  0, /* todo_flags_start */
  0, /* todo_flags_finish */
};

class pass_musttail : public gimple_opt_pass
{
public:
  pass_musttail (gcc::context *ctxt)
    : gimple_opt_pass (pass_data_musttail, ctxt)
  {}

  /* opt_pass methods: */
  /* This pass is only used when the other tail call pass
     doesn't run to make [[musttail]] still work.  But only
     run it when there is actually a musttail in the function.  */
  bool gate (function *f) final override
  {
    return f->has_musttail;
  }
  unsigned int execute (function *) final override
  {
    return tree_optimize_tail_calls_1 (true, true, true);
  }

}; // class pass_musttail

} // anon namespace

gimple_opt_pass *
make_pass_musttail (gcc::context *ctxt)
{
  return new pass_musttail (ctxt);
}
