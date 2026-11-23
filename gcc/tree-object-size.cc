/* __builtin_object_size (ptr, object_size_type) computation
   Copyright (C) 2004-2026 Free Software Foundation, Inc.
   Contributed by Jakub Jelinek <jakub@redhat.com>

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
#include "tree.h"
#include "gimple.h"
#include "tree-pass.h"
#include "ssa.h"
#include "gimple-pretty-print.h"
#include "fold-const.h"
#include "tree-object-size.h"
#include "gimple-iterator.h"
#include "gimple-fold.h"
#include "tree-cfg.h"
#include "tree-dfa.h"
#include "stringpool.h"
#include "attribs.h"
#include "builtins.h"
#include "gimplify-me.h"
#include "gimplify.h"
#include "tree-ssa-dce.h"
#include "gimple-range.h"
#include "cfgloop.h"
#include "tree-data-ref.h"
#include "tree-ssa-loop-ivopts.h"

struct object_size_info
{
  int object_size_type;
  unsigned char pass;
  bool changed;
  bitmap visited, reexamine;
  unsigned int *depths;
  unsigned int *stack, *tos;
};

struct GTY(()) object_size
{
  /* Estimate of bytes till the end of the object.  */
  tree size;
  /* Estimate of the size of the whole object.  */
  tree wholesize;
  /* For a maximum dynamic subobject size, NULL when SIZE is always a size, or
     else nonzero when SIZE may be one of the encodings of a pointer outside
     of its subobject that size_outside_subobject describes.  */
  tree encoded;
};

static tree compute_object_offset (tree, const_tree);
static bool addr_object_size (struct object_size_info *,
			      const_tree, int, tree *, tree *t = NULL,
			      tree * = NULL);
static tree alloc_object_size (const gcall *, int);
static tree access_with_size_object_size (const gcall *, int);
static tree pass_through_call (const gcall *);
static void collect_object_sizes_for (struct object_size_info *, tree);
static void expr_object_size (struct object_size_info *, tree, tree);
static bool merge_object_sizes (struct object_size_info *, tree, tree);
static bool plus_stmt_object_size (struct object_size_info *, tree, gimple *);
static bool object_size_variable_offset_p (tree, bool = false);
static bool object_size_unfolded_step_p (tree);
static bool object_size_negative_offset_p (tree);
static bool object_size_negative_constant_p (tree);
static bool object_size_may_step_back_p (tree);
static bool object_size_step_repeats_p (tree, tree);
static bool object_size_step_returns_p (tree, tree, tree);
static bool object_size_offset_steps_back_p (tree, bool);
static bool object_size_step_goes_back_p (tree, tree, bool);
static bool cond_expr_object_size (struct object_size_info *, tree, gimple *);
static void init_offset_limit (void);
static void check_for_plus_in_loops (struct object_size_info *, tree);
static void check_for_plus_in_loops_1 (struct object_size_info *, tree,
				       unsigned int);

/* object_sizes[0] is upper bound for the object size and number of bytes till
   the end of the object.
   object_sizes[1] is upper bound for the object size and number of bytes till
   the end of the subobject (innermost array or field with address taken).
   object_sizes[2] is lower bound for the object size and number of bytes till
   the end of the object and object_sizes[3] lower bound for subobject.

   For static object sizes, the object size and the bytes till the end of the
   object are both INTEGER_CST.  In the dynamic case, they are finally either a
   gimple variable or an INTEGER_CST.  */
static vec<object_size> object_sizes[OST_END];

/* Bitmaps what object sizes have been computed already.  */
static bitmap computed[OST_END];

/* The answers of object_size_open_start_p: the pointers that may come from a
   parameter or the result of .ACCESS_WITH_SIZE, the ones that may come from
   anything else, and the ones that may have gone through a loop.  A pointer in
   neither of the first two doesn't have an answer yet.  */
static bitmap open_starts;
static bitmap closed_starts;
static bitmap looping_starts;

/* Maximum value of offset we consider to be addition.  */
static unsigned HOST_WIDE_INT offset_limit;

/* Tell the generic SSA updater what kind of update is needed after the pass
   executes.  */
static unsigned todo;

/* Whether the object size pass running now is the early one, which sees a
   function's own statements before they're optimized.  */
static bool object_sizes_early;

/* Answers from object_size_step_repeats_p for the function at hand, by the SSA
   name version of a step's result: which steps have an answer, and which of
   those repeat.  */
static bitmap step_repeats_known;
static bitmap step_repeats;

/* The statement computing the address whose size the objsz pass is working out
   for one of its calls, or NULL at any other time.  An index in that address
   only needs to be in the range it has at this statement.  */
static gimple *object_size_stmt;

/* A ranger to look up indexes at OBJECT_SIZE_STMT, created on first use and
   kept until the pass is done with the function.  The pass only replaces the
   result of an object size call with a value that the call could have returned
   and folds the statements using it, so a range cached before that still
   covers every value the index can have afterwards.  */
static gimple_ranger *object_size_ranger;

/* Return true if VAL represents an initial size for OBJECT_SIZE_TYPE.  */

static inline bool
size_initval_p (tree val, int object_size_type)
{
  return ((object_size_type & OST_MINIMUM)
	  ? integer_all_onesp (val) : integer_zerop (val));
}

/* Return true if VAL represents an unknown size for OBJECT_SIZE_TYPE.  */

static inline bool
size_unknown_p (tree val, int object_size_type)
{
  return ((object_size_type & OST_MINIMUM)
	  ? integer_zerop (val) : integer_all_onesp (val));
}

/* Return true if VAL represents a valid size for OBJECT_SIZE_TYPE.  */

static inline bool
size_valid_p (tree val, int object_size_type)
{
  return ((object_size_type & OST_DYNAMIC) || TREE_CODE (val) == INTEGER_CST);
}

/* Return true if VAL is usable as an object size in the object_sizes
   vectors.  */

static inline bool
size_usable_p (tree val)
{
  return TREE_CODE (val) == SSA_NAME || TREE_CODE (val) == INTEGER_CST;
}

/* Return true if sizes for OBJECT_SIZE_TYPE may encode a pointer outside of
   its subobject.  */

static inline bool
object_size_encodes_p (int object_size_type)
{
  return ((object_size_type & (OST_DYNAMIC | OST_SUBOBJECT | OST_MINIMUM))
	  == (OST_DYNAMIC | OST_SUBOBJECT));
}

/* Return a tree with initial value for OBJECT_SIZE_TYPE.  */

static inline tree
size_initval (int object_size_type)
{
  return ((object_size_type & OST_MINIMUM)
	  ? TYPE_MAX_VALUE (sizetype) : size_zero_node);
}

/* Return a tree with unknown value for OBJECT_SIZE_TYPE.  */

static inline tree
size_unknown (int object_size_type)
{
  return ((object_size_type & OST_MINIMUM)
	  ? size_zero_node : TYPE_MAX_VALUE (sizetype));
}

/* Grow object_sizes[OBJECT_SIZE_TYPE] to num_ssa_names.  */

static inline void
object_sizes_grow (int object_size_type)
{
  if (num_ssa_names > object_sizes[object_size_type].length ())
    object_sizes[object_size_type].safe_grow (num_ssa_names, true);
}

/* Release object_sizes[OBJECT_SIZE_TYPE].  */

static inline void
object_sizes_release (int object_size_type)
{
  object_sizes[object_size_type].release ();
}

/* Return true if object_sizes[OBJECT_SIZE_TYPE][VARNO] is unknown.  */

static inline bool
object_sizes_unknown_p (int object_size_type, unsigned varno)
{
  return size_unknown_p (object_sizes[object_size_type][varno].size,
			 object_size_type);
}

/* Return the raw size expression for VARNO corresponding to OSI.  This returns
   the TREE_VEC as is and should only be used during gimplification.  */

static inline object_size
object_sizes_get_raw (struct object_size_info *osi, unsigned varno)
{
  gcc_assert (osi->pass != 0);
  return object_sizes[osi->object_size_type][varno];
}

/* Return a size tree for VARNO corresponding to OSI.  If WHOLE is true, return
   the whole object size.  Use this for building size expressions based on size
   of VARNO.  */

static inline tree
object_sizes_get (struct object_size_info *osi, unsigned varno,
		  bool whole = false)
{
  tree ret;
  int object_size_type = osi->object_size_type;

  if (whole)
    ret = object_sizes[object_size_type][varno].wholesize;
  else
    ret = object_sizes[object_size_type][varno].size;

  if (object_size_type & OST_DYNAMIC)
    {
      if (TREE_CODE (ret) == MODIFY_EXPR)
	return TREE_OPERAND (ret, 0);
      else if (TREE_CODE (ret) == TREE_VEC)
	return TREE_VEC_ELT (ret, TREE_VEC_LENGTH (ret) - 1);
      else
	gcc_checking_assert (size_usable_p (ret));
    }

  return ret;
}

/* Return the flag for VARNO corresponding to OSI that tells whether its size
   may be an encoding, like object_sizes_get does for the size.  */

static inline tree
object_sizes_get_encoded (struct object_size_info *osi, unsigned varno)
{
  tree ret = object_sizes[osi->object_size_type][varno].encoded;

  if (ret && TREE_CODE (ret) == MODIFY_EXPR)
    return TREE_OPERAND (ret, 0);
  else if (ret && TREE_CODE (ret) == TREE_VEC)
    return TREE_VEC_ELT (ret, TREE_VEC_LENGTH (ret) - 1);
  return ret;
}

/* Set size for VARNO corresponding to OSI to VAL.  */

static inline void
object_sizes_initialize (struct object_size_info *osi, unsigned varno,
			 tree val, tree wholeval, tree encoded = NULL_TREE)
{
  int object_size_type = osi->object_size_type;

  object_sizes[object_size_type][varno].size = val;
  object_sizes[object_size_type][varno].wholesize = wholeval;
  object_sizes[object_size_type][varno].encoded = encoded;
}

/* Return a MODIFY_EXPR for cases where SSA and EXPR have the same type.  The
   TREE_VEC is returned only in case of PHI nodes.  */

static tree
bundle_sizes (tree name, tree expr)
{
  gcc_checking_assert (TREE_TYPE (name) == sizetype);

  if (TREE_CODE (expr) == TREE_VEC)
    {
      TREE_VEC_ELT (expr, TREE_VEC_LENGTH (expr) - 1) = name;
      return expr;
    }

  gcc_checking_assert (types_compatible_p (TREE_TYPE (expr), sizetype));
  return build2 (MODIFY_EXPR, sizetype, name, expr);
}

/* Set size for VARNO corresponding to OSI to VAL if it is the new minimum or
   maximum.  For static sizes, each element of TREE_VEC is always INTEGER_CST
   throughout the computation.  For dynamic sizes, each element may either be a
   gimple variable, a MODIFY_EXPR or a TREE_VEC.  The MODIFY_EXPR is for
   expressions that need to be gimplified.  TREE_VECs are special, they're
   emitted only for GIMPLE_PHI and the PHI result variable is the last element
   of the vector.  ENCODED is the flag that tells whether VAL may be an
   encoding, and it's handled like VAL.  */

static bool
object_sizes_set (struct object_size_info *osi, unsigned varno, tree val,
		  tree wholeval, tree encoded = NULL_TREE)
{
  int object_size_type = osi->object_size_type;
  object_size osize = object_sizes[object_size_type][varno];
  bool changed = true;

  tree oldval = osize.size;
  tree old_wholeval = osize.wholesize;

  if (!object_size_encodes_p (object_size_type)
      || size_unknown_p (val, object_size_type)
      || (encoded && integer_zerop (encoded)))
    encoded = NULL_TREE;

  if (object_size_type & OST_DYNAMIC)
    {
      if (bitmap_bit_p (osi->reexamine, varno))
	{
	  val = bundle_sizes (oldval, val);
	  wholeval = bundle_sizes (old_wholeval, wholeval);
	  if (osize.encoded)
	    encoded = bundle_sizes (osize.encoded,
				    encoded ? encoded : size_zero_node);
	}
      else
	{
	  gcc_checking_assert (size_initval_p (oldval, object_size_type));
	  gcc_checking_assert (size_initval_p (old_wholeval,
					       object_size_type));
	  /* For dynamic object sizes, all object sizes that are not gimple
	     variables will need to be gimplified.  */
	  if (wholeval != val && !size_usable_p (wholeval))
	    {
	      bitmap_set_bit (osi->reexamine, varno);
	      wholeval = bundle_sizes (make_ssa_name (sizetype), wholeval);
	    }
	  if (!size_usable_p (val))
	    {
	      bitmap_set_bit (osi->reexamine, varno);
	      tree newval = bundle_sizes (make_ssa_name (sizetype), val);
	      if (val == wholeval)
		wholeval = newval;
	      val = newval;
	    }
	  /* If the new value is a temporary variable, mark it for
	     reexamination.  */
	  else if (TREE_CODE (val) == SSA_NAME && !SSA_NAME_DEF_STMT (val))
	    bitmap_set_bit (osi->reexamine, varno);
	  if (encoded && !size_usable_p (encoded))
	    {
	      bitmap_set_bit (osi->reexamine, varno);
	      encoded = bundle_sizes (make_ssa_name (sizetype), encoded);
	    }
	  else if (encoded && TREE_CODE (encoded) == SSA_NAME
		   && !SSA_NAME_DEF_STMT (encoded))
	    bitmap_set_bit (osi->reexamine, varno);
	}
    }
  else
    {
      enum tree_code code = (object_size_type & OST_MINIMUM
			     ? MIN_EXPR : MAX_EXPR);

      val = size_binop (code, val, oldval);
      wholeval = size_binop (code, wholeval, old_wholeval);
      changed = (tree_int_cst_compare (val, oldval) != 0
		 || tree_int_cst_compare (old_wholeval, wholeval) != 0);
    }

  object_sizes[object_size_type][varno].size = val;
  object_sizes[object_size_type][varno].wholesize = wholeval;
  object_sizes[object_size_type][varno].encoded = encoded;

  return changed;
}

/* Set temporary SSA names for object size and whole size to resolve dependency
   loops in dynamic size computation.  */

static inline void
object_sizes_set_temp (struct object_size_info *osi, unsigned varno)
{
  tree val = object_sizes_get (osi, varno);

  if (size_initval_p (val, osi->object_size_type))
    {
      val = make_ssa_name (sizetype);
      tree wholeval = make_ssa_name (sizetype);
      tree encoded = (object_size_encodes_p (osi->object_size_type)
		      ? make_ssa_name (sizetype) : NULL_TREE);
      object_sizes_set (osi, varno, val, wholeval, encoded);
    }
}

/* Initialize OFFSET_LIMIT variable.  */
static void
init_offset_limit (void)
{
  if (tree_fits_uhwi_p (TYPE_MAX_VALUE (sizetype)))
    offset_limit = tree_to_uhwi (TYPE_MAX_VALUE (sizetype));
  else
    offset_limit = -1;
  offset_limit /= 2;
}

/* Bytes at end of the object with SZ from offset OFFSET.  If WHOLESIZE is not
   NULL_TREE, use it to get the net offset of the pointer, which should always
   be positive and hence, be within OFFSET_LIMIT for valid offsets.  */

static tree
size_for_offset (tree sz, tree offset, tree wholesize = NULL_TREE,
		 bool strict = true)
{
  gcc_checking_assert (types_compatible_p (TREE_TYPE (sz), sizetype));

  /* For negative offsets, if we have a distinct WHOLESIZE, use it to get a net
     offset from the whole object.  */
  if (wholesize && wholesize != sz
      && (TREE_CODE (sz) != INTEGER_CST
	  || TREE_CODE (wholesize) != INTEGER_CST
	  || tree_int_cst_compare (sz, wholesize)))
    {
      gcc_checking_assert (types_compatible_p (TREE_TYPE (wholesize),
					       sizetype));

      /* Restructure SZ - OFFSET as
	 WHOLESIZE - (WHOLESIZE + OFFSET - SZ) so that the offset part, i.e.
	 WHOLESIZE + OFFSET - SZ is only allowed to be positive.  */
      tree tmp = size_binop (MAX_EXPR, wholesize, sz);
      offset = fold_build2 (PLUS_EXPR, sizetype, tmp, offset);
      offset = fold_build2 (MINUS_EXPR, sizetype, offset, sz);
      sz = tmp;
    }

  /* Safe to convert now, since a valid net offset should be non-negative.  */
  if (!useless_type_conversion_p (sizetype, TREE_TYPE (offset)))
    offset = fold_convert (sizetype, offset);

  if (TREE_CODE (offset) == INTEGER_CST)
    {
      if (integer_zerop (offset))
	return sz;

      /* Negative or too large offset even after adjustment, cannot be within
	 bounds of an object.  The exception here is when the base object size
	 has been overestimated (e.g. through PHI nodes or a COND_EXPR) and the
	 adjusted offset remains negative.  If the caller wants to be
	 permissive, return the base size.  */
      if (compare_tree_int (offset, offset_limit) > 0)
	{
	  if (strict)
	    return size_zero_node;
	  else
	    return sz;
	}
    }

  return size_binop (MINUS_EXPR, size_binop (MAX_EXPR, sz, offset), offset);
}

/* Compute offset of EXPR within VAR.  Return error_mark_node
   if unknown.  */

static tree
compute_object_offset (tree expr, const_tree var)
{
  enum tree_code code = PLUS_EXPR;
  tree base, off, t;

  if (expr == var)
    return size_zero_node;

  switch (TREE_CODE (expr))
    {
    case COMPONENT_REF:
      base = compute_object_offset (TREE_OPERAND (expr, 0), var);
      if (base == error_mark_node)
	return base;

      t = TREE_OPERAND (expr, 1);
      off = size_binop (PLUS_EXPR,
			component_ref_field_offset (expr),
			size_int (tree_to_uhwi (DECL_FIELD_BIT_OFFSET (t))
				  / BITS_PER_UNIT));
      break;

    case REALPART_EXPR:
    CASE_CONVERT:
    case VIEW_CONVERT_EXPR:
    case NON_LVALUE_EXPR:
      return compute_object_offset (TREE_OPERAND (expr, 0), var);

    case IMAGPART_EXPR:
      base = compute_object_offset (TREE_OPERAND (expr, 0), var);
      if (base == error_mark_node)
	return base;

      off = TYPE_SIZE_UNIT (TREE_TYPE (expr));
      break;

    case ARRAY_REF:
      base = compute_object_offset (TREE_OPERAND (expr, 0), var);
      if (base == error_mark_node)
	return base;

      t = TREE_OPERAND (expr, 1);
      tree low_bound, unit_size;
      low_bound = array_ref_low_bound (const_cast<tree> (expr));
      unit_size = array_ref_element_size (const_cast<tree> (expr));
      if (! integer_zerop (low_bound))
	t = fold_build2 (MINUS_EXPR, TREE_TYPE (t), t, low_bound);
      if (TREE_CODE (t) == INTEGER_CST && tree_int_cst_sgn (t) < 0)
	{
	  code = MINUS_EXPR;
	  t = fold_build1 (NEGATE_EXPR, TREE_TYPE (t), t);
	}
      t = fold_convert (sizetype, t);
      off = size_binop (MULT_EXPR, unit_size, t);
      break;

    case MEM_REF:
      gcc_assert (TREE_CODE (TREE_OPERAND (expr, 0)) == ADDR_EXPR);
      return wide_int_to_tree (sizetype, mem_ref_offset (expr));

    default:
      return error_mark_node;
    }

  return size_binop (code, base, off);
}

/* Return true if CONTAINER has a field of type INNER at OFFSET.  */

static bool
inner_at_offset (tree container, tree inner, tree offset)
{
  gcc_assert (RECORD_OR_UNION_TYPE_P (container));

  for (tree t = TYPE_FIELDS (container); t; t = DECL_CHAIN (t))
    {
      if (TREE_CODE (t) != FIELD_DECL)
	continue;

      /* Skip over fields at bit offsets that are not BITS_PER_UNIT aligned
	 to avoid an accidental truncated match with BYTE_POSITION below since
	 the address of such fields cannot be taken.  */
      if (wi::bit_and (wi::to_offset (DECL_FIELD_BIT_OFFSET (t)),
		       BITS_PER_UNIT - 1) != 0)
	continue;

      tree byte_offset = byte_position (t);
      if (TREE_CODE (byte_offset) != INTEGER_CST
	  || tree_int_cst_lt (offset, byte_offset))
	return false;

      /* For an array, check the element type, otherwise the actual type.  This
	 deliberately does not support the case of jumping from a pointer to
	 the middle of an array to its containing struct.  */
      tree t_type = TREE_TYPE (t);
      if (((TREE_CODE (t_type) == ARRAY_TYPE && TREE_TYPE (t_type) == inner)
	   || t_type == inner)
	  && tree_int_cst_equal (byte_offset, offset))
	return true;

      /* Nested structure or union, adjust the expected offset and dive in.  */
      if (RECORD_OR_UNION_TYPE_P (TREE_TYPE (t))
	  && inner_at_offset (TREE_TYPE (t), inner,
			      fold_build2 (MINUS_EXPR, sizetype, offset,
					   byte_offset)))
	return true;
    }

  return false;
}

/* For the input MEMREF of type MEMREF_TYPE, look for the presence of a field
   of BASE_TYPE at OFFSET and return an adjusted WHOLESIZE if found.  SIZE is
   what's left from the base of MEMREF, so what's left from the start of
   MEMREF_TYPE is OFFSET more than that.  WHOLESIZE has to cover it, but may do
   so already when the object that the base points into is known.  Making
   WHOLESIZE larger than both would put the address of MEMREF past the start of
   its object, where an offset to before the object looks valid.  */

static tree
get_wholesize_for_memref (tree memref, tree size, tree wholesize)
{
  tree base = TREE_OPERAND (memref, 0);
  tree offset = fold_convert (sizetype, TREE_OPERAND (memref, 1));
  tree memref_type = TREE_TYPE (memref);
  tree base_type = TREE_TYPE (base);

  if (POINTER_TYPE_P (base_type))
    base_type = TREE_TYPE ((base_type));

  if (dump_file && (dump_flags & TDF_DETAILS))
    {
      fprintf (dump_file, "wholesize_for_memref: ");
      print_generic_expr (dump_file, wholesize, dump_flags);
      fprintf (dump_file, ", offset: ");
      print_generic_expr (dump_file, offset, dump_flags);
      fprintf (dump_file, "\n");
    }

  if (TREE_CODE (offset) != INTEGER_CST
      || compare_tree_int (offset, offset_limit) < 0
      || !RECORD_OR_UNION_TYPE_P (memref_type))
    return wholesize;

  offset = fold_build1 (NEGATE_EXPR, sizetype, offset);

  if (inner_at_offset (memref_type, base_type, offset))
    wholesize = size_binop (MAX_EXPR, wholesize,
			    size_binop (PLUS_EXPR, size, offset));

  if (dump_file && (dump_flags & TDF_DETAILS))
    {
      fprintf (dump_file, "    new wholesize: ");
      print_generic_expr (dump_file, wholesize, dump_flags);
      fprintf (dump_file, "\n");
    }

  return wholesize;
}

/* Return true if the static sizes computed for PTR may come from more than one
   pointer.  A PHI or COND_EXPR takes the maximum of the sizes and the maximum
   of the whole sizes independently, so the resulting pair may not describe any
   single pointer and a net offset derived from it means nothing.  */

static bool
object_size_merged_p (tree ptr)
{
  /* Give up on a long chain, since assuming a merge only loses precision.  */
  for (int i = 0; i < param_ssa_name_def_chain_limit; i++)
    {
      if (TREE_CODE (ptr) == ADDR_EXPR)
	{
	  tree base = TREE_OPERAND (ptr, 0);
	  while (handled_component_p (base))
	    base = TREE_OPERAND (base, 0);
	  if (TREE_CODE (base) != MEM_REF)
	    return false;
	  ptr = TREE_OPERAND (base, 0);
	  continue;
	}

      if (TREE_CODE (ptr) != SSA_NAME)
	return false;

      gimple *stmt = SSA_NAME_DEF_STMT (ptr);
      switch (gimple_code (stmt))
	{
	case GIMPLE_PHI:
	  if (gimple_phi_num_args (stmt) != 1)
	    return true;
	  ptr = gimple_phi_arg_def (stmt, 0);
	  break;

	case GIMPLE_CALL:
	  ptr = pass_through_call (as_a <gcall *> (stmt));
	  if (!ptr)
	    return false;
	  break;

	case GIMPLE_ASSIGN:
	  if (gimple_assign_rhs_code (stmt) == COND_EXPR)
	    return true;
	  if (gimple_assign_rhs_code (stmt) != POINTER_PLUS_EXPR
	      && !gimple_assign_single_p (stmt)
	      && !gimple_assign_unary_nop_p (stmt))
	    return false;
	  ptr = gimple_assign_rhs1 (stmt);
	  break;

	default:
	  return false;
	}
    }

  return true;
}

/* Return true if every pointer that PTR may come from is a parameter or the
   result of .ACCESS_WITH_SIZE, and set *SOME to whether at least one of them
   is such a pointer.  A static size doesn't count a pointer that goes through a
   loop as such a pointer, since the size of a pointer walking below the
   parameter would grow with each step and keep compute_builtin_object_size from
   ever reaching a fixed point.  A dynamic size has no fixed point to reach,
   since it gets its own PHI that grows with each step at run time.

   There's a call to this for each step back from a pointer, and all steps of a
   loop can lead to the same pointers.  The walk therefore keeps its answer and
   stops at a pointer that already has one.  */

static bool
object_size_open_start_p (tree ptr, int object_size_type, bool *some)
{
  auto_bitmap visited, active;
  auto_vec<tree, 16> worklist;
  tree start = ptr;
  bool closed = false;
  bool loop = false;

  *some = false;
  worklist.safe_push (ptr);
  while (!worklist.is_empty () && !(closed && *some))
    {
      ptr = worklist.pop ();
      if (!ptr)
	{
	  /* Everything that the next name comes from has been looked at.  */
	  ptr = worklist.pop ();
	  bitmap_clear_bit (active, SSA_NAME_VERSION (ptr));
	  continue;
	}

      if (TREE_CODE (ptr) == ADDR_EXPR)
	{
	  tree base = TREE_OPERAND (ptr, 0);
	  while (handled_component_p (base))
	    base = TREE_OPERAND (base, 0);
	  if (TREE_CODE (base) == MEM_REF)
	    worklist.safe_push (TREE_OPERAND (base, 0));
	  else
	    closed = true;
	  continue;
	}

      if (TREE_CODE (ptr) != SSA_NAME)
	{
	  closed = true;
	  continue;
	}

      unsigned int version = SSA_NAME_VERSION (ptr);
      bool known_open = bitmap_bit_p (open_starts, version);
      bool known_closed = bitmap_bit_p (closed_starts, version);
      if (known_open || known_closed)
	{
	  *some |= known_open;
	  closed |= known_closed;
	  loop |= bitmap_bit_p (looping_starts, version);
	  continue;
	}

      if (!bitmap_set_bit (visited, version))
	{
	  /* A name that comes from itself is in a loop.  */
	  loop |= bitmap_bit_p (active, version);
	  continue;
	}

      /* Mark the end of the operands with a null pointer.  */
      bitmap_set_bit (active, version);
      worklist.safe_push (ptr);
      worklist.safe_push (NULL_TREE);

      gimple *stmt = SSA_NAME_DEF_STMT (ptr);
      switch (gimple_code (stmt))
	{
	case GIMPLE_NOP:
	  if (SSA_NAME_VAR (ptr)
	      && TREE_CODE (SSA_NAME_VAR (ptr)) == PARM_DECL)
	    *some = true;
	  else
	    closed = true;
	  break;

	case GIMPLE_PHI:
	  for (unsigned i = 0; i < gimple_phi_num_args (stmt); i++)
	    worklist.safe_push (gimple_phi_arg_def (stmt, i));
	  break;

	case GIMPLE_CALL:
	  if (gimple_call_internal_p (stmt, IFN_ACCESS_WITH_SIZE))
	    *some = true;
	  else if ((ptr = pass_through_call (as_a <gcall *> (stmt))))
	    worklist.safe_push (ptr);
	  else
	    closed = true;
	  break;

	case GIMPLE_ASSIGN:
	  if (gimple_assign_rhs_code (stmt) == COND_EXPR)
	    {
	      worklist.safe_push (gimple_assign_rhs2 (stmt));
	      worklist.safe_push (gimple_assign_rhs3 (stmt));
	    }
	  else if (gimple_assign_rhs_code (stmt) == POINTER_PLUS_EXPR
		   || gimple_assign_single_p (stmt)
		   || gimple_assign_unary_nop_p (stmt))
	    worklist.safe_push (gimple_assign_rhs1 (stmt));
	  else
	    closed = true;
	  break;

	default:
	  closed = true;
	  break;
	}
    }

  if (TREE_CODE (start) == SSA_NAME)
    {
      unsigned int version = SSA_NAME_VERSION (start);
      if (*some)
	bitmap_set_bit (open_starts, version);
      if (closed)
	bitmap_set_bit (closed_starts, version);
      if (loop)
	bitmap_set_bit (looping_starts, version);
    }

  return !closed && (!loop || (object_size_type & OST_DYNAMIC));
}

/* Return the whole size to use for computing the size at a possibly negative
   offset from PTR, whose whole size is WHOLESIZE.  An access attribute or
   counted_by only describes the bytes from the pointer onward, so such a
   pointer may be anywhere in the object and a whole size equal to its size
   would wrongly claim that it's at the start, turning a negative offset into a
   size of 0.  Use offset_limit, the most that any object can have, as the whole
   size instead.  A valid negative offset can't step back further than the
   object extends before the pointer, which is at most offset_limit minus the
   size, so its net offset in size_for_offset is never negative.  A valid
   positive offset leaves a net offset of at most offset_limit, and
   size_for_offset then yields the size minus the offset in either direction.
   Anything smaller than offset_limit would turn a valid step back further than
   it into a size of 0.  This is only right for a maximum size, since a minimum
   size must stay at unknown when the bytes before the pointer aren't known to
   exist.  The result isn't a real whole size, so it must not be recorded for
   PTR + OFFSET.

   When only some of the pointers that PTR may come from are such pointers,
   no single whole size is right for OFFSET: WHOLESIZE turns a step back from
   the open ones into a size of 0, while offset_limit makes up a size for the
   others that they don't have.  Return NULL_TREE in that case if OFFSET may be
   negative, meaning that the size is unknown.  A positive offset leaves the
   size minus the offset with either whole size, so WHOLESIZE still works for
   it.  */

static tree
wholesize_for_offset (tree ptr, tree offset, tree wholesize,
		      int object_size_type)
{
  bool some;

  if ((object_size_type & OST_MINIMUM)
      || size_unknown_p (wholesize, object_size_type)
      || (TREE_CODE (wholesize) == INTEGER_CST
	  && compare_tree_int (wholesize, offset_limit) >= 0))
    return wholesize;

  if (object_size_open_start_p (ptr, object_size_type, &some))
    return build_int_cstu (sizetype, offset_limit);

  if (some
      && (TREE_CODE (offset) != INTEGER_CST
	  || compare_tree_int (offset, offset_limit) > 0))
    return NULL_TREE;

  return wholesize;
}

/* Returns the size of the object designated by DECL considering its
   initializer if it either has one or if it would not affect its size,
   otherwise the size of the object without the initializer when MIN
   is true, else null.  An object's initializer affects the object's
   size if it's a struct type with a flexible array member.  */

tree
decl_init_size (tree decl, bool min)
{
  tree size = DECL_SIZE_UNIT (decl);
  tree type = TREE_TYPE (decl);

  /* The definition of an extern object can initialize any number of elements
     of a flexible array member, which may be in a nested struct or union.  So
     can a strong definition that replaces a weak one.  */
  if (RECORD_OR_UNION_TYPE_P (type)
      && TYPE_INCLUDES_FLEXARRAY (type)
      && decl_size_may_grow_p (decl))
    return min ? TYPE_SIZE_UNIT (type) : NULL_TREE;

  if (TREE_CODE (type) != RECORD_TYPE)
    return size;

  tree last = last_field (type);
  if (!last)
    return size;

  tree last_type = TREE_TYPE (last);
  if (TREE_CODE (last_type) != ARRAY_TYPE
      || TYPE_SIZE (last_type))
    return size;

  /* Use TYPE_SIZE_UNIT; DECL_SIZE_UNIT sometimes reflects the size
     of the initializer and sometimes doesn't.  */
  size = TYPE_SIZE_UNIT (type);
  tree ref = build3 (COMPONENT_REF, type, decl, last, NULL_TREE);
  tree compsize = component_ref_size (ref);
  if (!compsize)
    return min ? size : NULL_TREE;

  /* The size includes tail padding and initializer elements.  */
  tree pos = byte_position (last);
  size = fold_build2 (PLUS_EXPR, TREE_TYPE (size), pos, compsize);
  return size;
}

/* Return true if a constant index below the start of its array is on the
   way from VAR down to PT_VAR.  An unsigned index that's negative as an
   offset, like (size_t) -1, counts too, since the address wraps around to
   below the array just as it does for -1.  */

static bool
object_size_index_below_p (tree var, const_tree pt_var)
{
  for (tree v = var; v != pt_var && handled_component_p (v);
       v = TREE_OPERAND (v, 0))
    if (TREE_CODE (v) == ARRAY_REF
	&& TREE_CODE (TREE_OPERAND (v, 1)) == INTEGER_CST)
      {
	tree idx = TREE_OPERAND (v, 1);
	tree low = array_ref_low_bound (v);
	if (TREE_CODE (low) == INTEGER_CST
	    && (tree_int_cst_lt (idx, low)
		|| object_size_negative_offset_p (idx)))
	  return true;
      }
  return false;
}

/* Return true if the range of the index IDX shows that it isn't negative as an
   offset.  An unsigned index as wide as an offset is negative as one when its
   top bit is set.  An index wider than an offset is truncated to one, which
   can turn it negative whatever its sign, unless its range fits in the
   non-negative half of an offset.  The objsz pass looks up the range at the
   statement computing the address, where it also reflects the conditions that
   statement is under, such as a bounds check on the index.  Elsewhere only the
   range that IDX has everywhere is known.  */

static bool
object_size_index_nonnegative_p (tree idx)
{
  tree type = TREE_TYPE (idx);
  if (!INTEGRAL_TYPE_P (type))
    return false;

  wide_int lo, hi;
  if (TREE_CODE (idx) == INTEGER_CST)
    lo = hi = wi::to_wide (idx);
  else if (TREE_CODE (idx) == SSA_NAME)
    {
      int_range_max r;
      bool known;
      if (object_size_stmt)
	{
	  if (!object_size_ranger)
	    object_size_ranger = new gimple_ranger;
	  known = object_size_ranger->range_of_expr (r, idx, object_size_stmt);
	}
      else
	known = get_range_query (cfun)->range_of_expr (r, idx);
      if (!known || r.undefined_p ())
	return false;
      lo = r.lower_bound ();
      hi = r.upper_bound ();
    }
  else
    return false;

  if (TYPE_PRECISION (type) > TYPE_PRECISION (sizetype))
    return (!wi::neg_p (lo, TYPE_SIGN (type))
	    && wi::le_p (hi, wi::uhwi (offset_limit, TYPE_PRECISION (type)),
			 TYPE_SIGN (type)));
  if (TYPE_UNSIGNED (type))
    return !wi::neg_p (hi, SIGNED);
  return !wi::neg_p (lo, SIGNED);
}

/* The answers object_size_runtime_index_below_p keeps: the statement they
   are for, and by the SSA name version of an index, which indexes have an
   answer and which of those may take an array reference below its array.  */

static gimple *index_below_stmt;
static bitmap index_below_known;
static bitmap index_below;

/* Return true if the index IDX may take an array reference below the start of
   its array: IDX is wider than sizetype or may come from a step back, and it
   may be negative at OBJECT_SIZE_STMT.  An unsigned index as wide as sizetype
   counts when it's computed by a subtraction.  Without one, it's taken as an
   index that goes forward, even though a size_t can hold a value that's
   negative as an offset.  Such an index is undefined, and a check for it would
   cost several instructions at every size_t index without a known bound.

   The pass can ask this about the same index several times while it works out
   the size of the address at one statement, so the answer for an SSA name is
   kept until the pass moves on to another statement.  The answer only depends
   on IDX and the statement, since object_size_offset_steps_back_p walks with a
   limit of its own.  */

static bool
object_size_runtime_index_below_p (tree idx)
{
  bool keep = object_size_stmt && TREE_CODE (idx) == SSA_NAME;

  if (keep)
    {
      if (index_below_stmt != object_size_stmt)
	{
	  if (index_below_known)
	    {
	      bitmap_clear (index_below_known);
	      bitmap_clear (index_below);
	    }
	  else
	    {
	      index_below_known = BITMAP_ALLOC (NULL);
	      index_below = BITMAP_ALLOC (NULL);
	    }
	  index_below_stmt = object_size_stmt;
	}

      if (bitmap_bit_p (index_below_known, SSA_NAME_VERSION (idx)))
	return bitmap_bit_p (index_below, SSA_NAME_VERSION (idx));
    }

  bool below = ((TYPE_PRECISION (TREE_TYPE (idx)) > TYPE_PRECISION (sizetype)
		 || object_size_offset_steps_back_p (idx, false))
		&& !object_size_index_nonnegative_p (idx));

  if (keep)
    {
      bitmap_set_bit (index_below_known, SSA_NAME_VERSION (idx));
      if (below)
	bitmap_set_bit (index_below, SSA_NAME_VERSION (idx));
    }

  return below;
}

/* Return true if an index on the way from REF down to VAR may take the address
   below the start of VAR at run time.  An index of an unsigned type narrower
   than an offset can't, since it's zero extended, and neither can an index
   whose range shows it isn't negative.  The way an index is computed only
   tells that much when it's built from values that can't be negative, which
   leaves out an ordinary int index that a condition or a loop bound keeps from
   going negative.  It tells nothing about an index wider than an offset, since
   even an unsigned one can turn negative when it's truncated to an offset.  */

static bool
object_size_index_may_go_below_p (tree ref, const_tree var)
{
  for (tree v = ref; v != var && handled_component_p (v);
       v = TREE_OPERAND (v, 0))
    if (TREE_CODE (v) == ARRAY_REF)
      {
	tree idx = TREE_OPERAND (v, 1);
	tree type = TREE_TYPE (idx);
	if (!integer_zerop (array_ref_low_bound (v)))
	  return true;
	if (INTEGRAL_TYPE_P (type)
	    && TYPE_UNSIGNED (type)
	    && TYPE_PRECISION (type) < TYPE_PRECISION (sizetype))
	  continue;
	if (object_size_runtime_index_below_p (idx))
	  return true;
      }
  return false;
}

/* Return the largest of the offsets, in sizetype, of the indexes on the way
   from VAR down to PT_VAR that may be negative at run time, each from the
   array it indexes, or NULL_TREE if none of them may be.  A negative offset
   is above offset_limit in sizetype, so the result is above it when any of
   those indexes is negative.  Such an index selects a subobject before the
   start of its array, as N does in &s.m[n][3], which puts VAR outside of that
   array.  An index into PT_VAR itself is left out when PT_VAR is a
   declaration, since a negative index there takes the pointer out of the
   object, where going by the object could only give a smaller size than going
   by VAR.  */

static tree
object_size_outer_index_offset (tree var, const_tree pt_var)
{
  tree max_off = NULL_TREE;
  for (tree v = var; v != pt_var && handled_component_p (v);
       v = TREE_OPERAND (v, 0))
    {
      if (TREE_CODE (v) != ARRAY_REF
	  || (TREE_OPERAND (v, 0) == pt_var && TREE_CODE (pt_var) != MEM_REF)
	  || !object_size_index_may_go_below_p (v, TREE_OPERAND (v, 0)))
	continue;

      tree off = compute_object_offset (v, TREE_OPERAND (v, 0));
      if (off == error_mark_node || TREE_CODE (off) == INTEGER_CST)
	continue;

      off = fold_convert (sizetype, off);
      max_off = max_off ? size_binop (MAX_EXPR, max_off, off) : off;
    }
  return max_off;
}

/* Return true if every index on the way from REF down to the declaration
   PT_VAR that may be negative takes the address REF out of PT_VAR when it is,
   as I does in &s.a[i].x when the array A is at the start of S.  That's known
   when the index is the only variable part of the address and the highest
   address a negative index can give, the offset of the array plus the offset
   of REF in the element less the size of the element, is below PT_VAR.  An
   index into PT_VAR itself always does.  Nothing is left from an address
   outside of PT_VAR, so going by PT_VAR can't give more than going by the
   subobject that REF is in then.  */

static bool
object_size_outer_index_leaves_p (tree ref, const_tree pt_var)
{
  for (tree v = ref; v != pt_var && handled_component_p (v);
       v = TREE_OPERAND (v, 0))
    {
      if (TREE_CODE (v) != ARRAY_REF
	  || TREE_OPERAND (v, 0) == pt_var
	  || !object_size_index_may_go_below_p (v, TREE_OPERAND (v, 0)))
	continue;

      tree off = compute_object_offset (v, TREE_OPERAND (v, 0));
      if (off == error_mark_node || TREE_CODE (off) == INTEGER_CST)
	continue;

      tree array_off = compute_object_offset (TREE_OPERAND (v, 0), pt_var);
      tree ref_off = compute_object_offset (ref, v);
      tree elt_size = TYPE_SIZE_UNIT (TREE_TYPE (v));
      if (!integer_zerop (array_ref_low_bound (v))
	  || array_off == error_mark_node
	  || ref_off == error_mark_node
	  || !elt_size
	  || !tree_fits_uhwi_p (array_off)
	  || !tree_fits_uhwi_p (ref_off)
	  || !tree_fits_uhwi_p (elt_size))
	return false;

      unsigned HOST_WIDE_INT esize = tree_to_uhwi (elt_size);
      unsigned HOST_WIDE_INT aoff = tree_to_uhwi (array_off);
      unsigned HOST_WIDE_INT roff = tree_to_uhwi (ref_off);
      if (aoff >= esize || roff >= esize || aoff + roff >= esize)
	return false;
    }
  return true;
}

/* Return true if the address PTR goes through a pointer to an array of
   structures with a variable index that may be negative, as I does in
   &p->a[i].x, or if DECLARED, also into an array of structures in a declared
   object where a negative index may stay in the object, as in &s.a[i].x.  The
   static maximum for that address goes by the member, which says nothing about
   what's left from there when the index is negative.  */

static bool
object_size_address_index_may_go_below_p (tree ptr, bool declared)
{
  tree ref = TREE_OPERAND (ptr, 0);
  tree base = get_base_address (ref);
  if (!base)
    return false;

  if (TREE_CODE (base) != MEM_REF)
    return declared && !object_size_outer_index_leaves_p (ref, base);

  for (tree v = ref; v != base && handled_component_p (v);
       v = TREE_OPERAND (v, 0))
    {
      if (TREE_CODE (v) != ARRAY_REF
	  || !object_size_index_may_go_below_p (v, TREE_OPERAND (v, 0)))
	continue;

      tree off = compute_object_offset (v, TREE_OPERAND (v, 0));
      if (off != error_mark_node && TREE_CODE (off) != INTEGER_CST)
	return true;
    }
  return false;
}

/* Return true if PTR, an address or an SSA name, is such an address or comes
   from one through pointer steps, copies, PHIs and conditional moves, as Q + 4
   does with Q set to &p->a[i].x[0].  The static maximum for a pointer stepped
   from such an address goes by the member too, whichever way the step goes.
   Stop at an address, since what its own base pointer came from doesn't
   change the subobject the address selects.  A chain too long to walk gives
   true, which is the conservative answer.  */

static bool
object_size_pointer_index_may_go_below_p (tree ptr, bool declared)
{
  auto_bitmap visited;
  auto_vec<tree, 8> worklist;
  int limit = param_ssa_name_def_chain_limit;

  worklist.safe_push (ptr);
  while (!worklist.is_empty ())
    {
      ptr = worklist.pop ();
      if (TREE_CODE (ptr) == ADDR_EXPR)
	{
	  if (object_size_address_index_may_go_below_p (ptr, declared))
	    return true;
	  continue;
	}

      if (TREE_CODE (ptr) != SSA_NAME
	  || !bitmap_set_bit (visited, SSA_NAME_VERSION (ptr)))
	continue;

      if (limit-- == 0)
	return true;

      gimple *stmt = SSA_NAME_DEF_STMT (ptr);
      if (gphi *phi = dyn_cast <gphi *> (stmt))
	for (unsigned i = 0; i < gimple_phi_num_args (phi); i++)
	  worklist.safe_push (gimple_phi_arg_def (phi, i));
      else if (gcall *call = dyn_cast <gcall *> (stmt))
	{
	  if (tree arg = pass_through_call (call))
	    worklist.safe_push (arg);
	}
      else if (is_gimple_assign (stmt))
	switch (gimple_assign_rhs_code (stmt))
	  {
	  case POINTER_PLUS_EXPR:
	    worklist.safe_push (gimple_assign_rhs1 (stmt));
	    break;

	  case COND_EXPR:
	    worklist.safe_push (gimple_assign_rhs2 (stmt));
	    worklist.safe_push (gimple_assign_rhs3 (stmt));
	    break;

	  default:
	    if (gimple_assign_single_p (stmt)
		&& TREE_CODE (gimple_assign_rhs1 (stmt)) == ADDR_EXPR)
	      {
		/* Look up the indexes of the address at STMT, where it's
		   computed, as collect_object_sizes_for does.  In a loop, the
		   address can come from an earlier iteration while the object
		   size call is under a check of the index's current value.  */
		gimple *outer_stmt = object_size_stmt;
		if (outer_stmt)
		  object_size_stmt = stmt;
		bool below
		  = object_size_address_index_may_go_below_p
		      (gimple_assign_rhs1 (stmt), declared);
		object_size_stmt = outer_stmt;
		if (below)
		  return true;
	      }
	    else if (gimple_assign_single_p (stmt)
		     || gimple_assign_unary_nop_p (stmt))
	      worklist.safe_push (gimple_assign_rhs1 (stmt));
	    break;
	  }
    }
  return false;
}

/* Compute __builtin_object_size for PTR, which is a ADDR_EXPR.
   OBJECT_SIZE_TYPE is the second argument from __builtin_object_size.
   If unknown, return size_unknown (object_size_type).  If PENCODED isn't
   null, set it to the flag that tells whether the size may be an encoding,
   as described for struct object_size.  */

static bool
addr_object_size (struct object_size_info *osi, const_tree ptr,
		  int object_size_type, tree *psize, tree *pwholesize,
		  tree *pencoded)
{
  tree pt_var, pt_var_size = NULL_TREE, pt_var_wholesize = NULL_TREE;
  tree var_size, bytes, wholebytes, encoded = NULL_TREE;

  gcc_assert (TREE_CODE (ptr) == ADDR_EXPR);

  /* Set to unknown and overwrite just before returning if the size
     could be determined.  */
  *psize = size_unknown (object_size_type);
  if (pwholesize)
    *pwholesize = size_unknown (object_size_type);
  if (pencoded)
    *pencoded = NULL_TREE;

  pt_var = TREE_OPERAND (ptr, 0);
  while (handled_component_p (pt_var))
    pt_var = TREE_OPERAND (pt_var, 0);

  if (!pt_var)
    return false;

  if (TREE_CODE (pt_var) == MEM_REF)
    {
      tree sz, wholesize;

      if (!osi || (object_size_type & OST_SUBOBJECT) != 0
	  || TREE_CODE (TREE_OPERAND (pt_var, 0)) != SSA_NAME)
	{
	  /* Keep the whole size of the enclosing object, since the size of the
	     base alone cannot tell how far a negative offset may go.  */
	  compute_builtin_object_size (TREE_OPERAND (pt_var, 0),
				       object_size_type & ~OST_SUBOBJECT, &sz,
				       &wholesize);
	  if (size_unknown_p (wholesize, object_size_type))
	    wholesize = sz;
	  wholesize = get_wholesize_for_memref (pt_var, sz, wholesize);
	}
      else
	{
	  tree var = TREE_OPERAND (pt_var, 0);
	  if (osi->pass == 0)
	    collect_object_sizes_for (osi, var);
	  if (bitmap_bit_p (computed[object_size_type],
			    SSA_NAME_VERSION (var)))
	    {
	      sz = object_sizes_get (osi, SSA_NAME_VERSION (var));
	      wholesize = object_sizes_get (osi, SSA_NAME_VERSION (var), true);
	      wholesize = get_wholesize_for_memref (pt_var, sz, wholesize);
	    }
	  else
	    sz = wholesize = size_unknown (object_size_type);
	}
      /* A static maximum merged from several pointers may have a net offset
	 that's negative for the pair even though it's valid for the pointer
	 actually used, so stay at the merged size instead of returning 0.
	 The same goes for a pointer with a variable offset: its static
	 maximum presumes that offset is 0, so a negative constant applied on
	 top of it says nothing about where the pointer really is.  */
      if (!size_unknown_p (sz, object_size_type))
	{
	  tree base = TREE_OPERAND (pt_var, 0);
	  bool strict = ((object_size_type & (OST_DYNAMIC | OST_MINIMUM))
			 || (!object_size_merged_p (base)
			     && !object_size_variable_offset_p (base)));
	  tree offwhole = wholesize_for_offset (base, TREE_OPERAND (pt_var, 1),
						wholesize, object_size_type);
	  if (!offwhole)
	    sz = size_unknown (object_size_type);
	  else
	    sz = size_for_offset (sz, TREE_OPERAND (pt_var, 1), offwhole,
				  strict);
	}

      if (!size_unknown_p (sz, object_size_type)
	  && (TREE_CODE (sz) != INTEGER_CST
	      || compare_tree_int (sz, offset_limit) < 0))
	{
	  pt_var_size = sz;
	  pt_var_wholesize = wholesize;
	}
    }
  else if (DECL_P (pt_var))
    {
      pt_var_size = pt_var_wholesize
	= decl_init_size (pt_var, object_size_type & OST_MINIMUM);
      /* If the size isn't known because of a flexible array member, the other
	 members still have the size of their type.  */
      if (!pt_var_size && !COMPLETE_TYPE_P (TREE_TYPE (pt_var)))
	return false;
    }
  else if (TREE_CODE (pt_var) == STRING_CST)
    pt_var_size = pt_var_wholesize = TYPE_SIZE_UNIT (TREE_TYPE (pt_var));
  else
    return false;

  if (pt_var_size)
    {
      /* Validate the size determined above if it is a constant.  */
      if (TREE_CODE (pt_var_size) == INTEGER_CST
	  && compare_tree_int (pt_var_size, offset_limit) >= 0)
	return false;
    }

  if (pt_var != TREE_OPERAND (ptr, 0))
    {
      tree var;

      if (object_size_type & OST_SUBOBJECT)
	{
	  var = TREE_OPERAND (ptr, 0);

	  while (var != pt_var
		 && TREE_CODE (var) != BIT_FIELD_REF
		 && TREE_CODE (var) != COMPONENT_REF
		 && TREE_CODE (var) != ARRAY_REF
		 && TREE_CODE (var) != ARRAY_RANGE_REF
		 && TREE_CODE (var) != REALPART_EXPR
		 && TREE_CODE (var) != IMAGPART_EXPR)
	    var = TREE_OPERAND (var, 0);
	  if (var != pt_var && TREE_CODE (var) == ARRAY_REF)
	    var = TREE_OPERAND (var, 0);
	  if (! TYPE_SIZE_UNIT (TREE_TYPE (var))
	      || ! tree_fits_uhwi_p (TYPE_SIZE_UNIT (TREE_TYPE (var)))
	      || (pt_var_size && TREE_CODE (pt_var_size) == INTEGER_CST
		  && tree_int_cst_lt (pt_var_size,
				      TYPE_SIZE_UNIT (TREE_TYPE (var)))))
	    var = pt_var;
	  /* A structure or union that ends in a flexible array member includes
	     the elements of that array, which its type doesn't count.  */
	  else if (DECL_P (pt_var)
		   && RECORD_OR_UNION_TYPE_P (TREE_TYPE (var))
		   && TYPE_INCLUDES_FLEXARRAY (TREE_TYPE (var)))
	    var = pt_var;
	  else if (var != pt_var && TREE_CODE (pt_var) == MEM_REF)
	    {
	      tree v = var;
	      /* For &X->fld, compute object size if fld isn't a flexible array
		 member.  */
	      bool is_flexible_array_mem_ref = false;
	      while (v && v != pt_var)
		switch (TREE_CODE (v))
		  {
		  case ARRAY_REF:
		    if (TYPE_SIZE_UNIT (TREE_TYPE (TREE_OPERAND (v, 0))))
		      {
			tree domain
			  = TYPE_DOMAIN (TREE_TYPE (TREE_OPERAND (v, 0)));
			if (domain && TYPE_MAX_VALUE (domain))
			  {
			    v = NULL_TREE;
			    break;
			  }
		      }
		    v = TREE_OPERAND (v, 0);
		    break;
		  case REALPART_EXPR:
		  case IMAGPART_EXPR:
		    v = NULL_TREE;
		    break;
		  case COMPONENT_REF:
		    /* When the ref is not to an aggregate type, i.e, an array,
		       a record or a union, it will not have flexible size,
		       compute the object size directly.  */
		    if (!AGGREGATE_TYPE_P (TREE_TYPE (v)))
		      {
			v = NULL_TREE;
			break;
		      }
		    /* if the ref is to a record or union type, but the type
		       does not include a flexible array recursively, compute
		       the object size directly.  */
		    if (RECORD_OR_UNION_TYPE_P (TREE_TYPE (v)))
		      {
			if (!TYPE_INCLUDES_FLEXARRAY (TREE_TYPE (v)))
			  {
			    v = NULL_TREE;
			    break;
			  }
			else
			  {
			    v = TREE_OPERAND (v, 0);
			    break;
			  }
		      }
		    /* Now the ref is to an array type.  */
		    gcc_assert (TREE_CODE (TREE_TYPE (v)) == ARRAY_TYPE);
		    is_flexible_array_mem_ref = array_ref_flexible_size_p (v);
		    while (v != pt_var && TREE_CODE (v) == COMPONENT_REF)
		      if (TREE_CODE (TREE_TYPE (TREE_OPERAND (v, 0)))
			  != UNION_TYPE
			  && TREE_CODE (TREE_TYPE (TREE_OPERAND (v, 0)))
			  != QUAL_UNION_TYPE)
			break;
		      else
			v = TREE_OPERAND (v, 0);
		    if (TREE_CODE (v) == COMPONENT_REF
			&& TREE_CODE (TREE_TYPE (TREE_OPERAND (v, 0)))
			   == RECORD_TYPE)
		      {
			/* compute object size only if v is not a
			   flexible array member.  */
			if (!is_flexible_array_mem_ref)
			  {
			    v = NULL_TREE;
			    break;
			  }
			v = TREE_OPERAND (v, 0);
		      }
		    while (v != pt_var && TREE_CODE (v) == COMPONENT_REF)
		      if (TREE_CODE (TREE_TYPE (TREE_OPERAND (v, 0)))
			  != UNION_TYPE
			  && TREE_CODE (TREE_TYPE (TREE_OPERAND (v, 0)))
			  != QUAL_UNION_TYPE)
			break;
		      else
			v = TREE_OPERAND (v, 0);
		    if (v != pt_var)
		      v = NULL_TREE;
		    else
		      v = pt_var;
		    break;
		  default:
		    v = pt_var;
		    break;
		  }
	      if (v == pt_var)
		var = pt_var;
	    }
	}
      else
	var = pt_var;

      /* An index below the start of a subobject leaves that subobject, so its
	 size says nothing about what's left from there.  This is the same
	 pointer that subtracting from the subobject's address gives, which may
	 still be inside the enclosing object, so go by that object as we do for
	 the subtraction.  Go by it as well when a constant index below the
	 start of an array selected the subobject or one containing it, as in
	 &s.m[-1][3] or &s.a[-1].x[1], since the subobject is then outside of
	 that array.  A variable index that may be negative is up to the dynamic
	 size below, which checks it at run time.  A static maximum presumes
	 that it isn't, since going by the enclosing object would lose the size
	 of the member for every signed index, as in &s.a[i].x.  The early objsz
	 pass doesn't cap a dynamic maximum with that static one, so the dynamic
	 size can still choose.  A minimum only needs to be a lower bound, so
	 zero or the subobject's size stays correct for those.  */
      if (!(object_size_type & OST_MINIMUM)
	  && var != pt_var
	  && (object_size_negative_offset_p
		(compute_object_offset (TREE_OPERAND (ptr, 0), var))
	      || object_size_index_below_p (var, pt_var)))
	var = pt_var;

      if (var != pt_var)
	{
	  var_size = TYPE_SIZE_UNIT (TREE_TYPE (var));
	  if (!TREE_CONSTANT (var_size))
	    var_size = get_or_create_ssa_default_def (cfun, var_size);
	  if (!var_size)
	    return false;
	}
      else if (!pt_var_size)
	return false;
      else
	var_size = pt_var_size;
      /* Compute what's left from PTR in V, which is VAR or PT_VAR, of size
	 VSIZE.  */
      auto size_from = [&] (tree v, tree vsize)
	{
	  tree off = compute_object_offset (TREE_OPERAND (ptr, 0), v);
	  if (off == error_mark_node)
	    return size_unknown (object_size_type);

	  /* An index can also go below what a MEM_REF's pointer points to,
	     which may be the middle of an object.  Work out the net offset
	     from the whole object, going easy on a static maximum that may
	     have been overestimated, the same as for the MEM_REF's own offset
	     above.  A dynamic size does so for any offset that isn't
	     constant, since it may turn out to be negative only at run time,
	     and the net offset gives the same size for one that doesn't.  */
	  tree sz;
	  if (v == pt_var
	      && TREE_CODE (pt_var) == MEM_REF
	      && !(object_size_type & OST_MINIMUM)
	      && (object_size_negative_offset_p (off)
		  || ((object_size_type & OST_DYNAMIC)
		      && TREE_CODE (off) != INTEGER_CST)))
	    {
	      tree base = TREE_OPERAND (pt_var, 0);
	      bool strict = ((object_size_type & OST_DYNAMIC)
			     || (!object_size_merged_p (base)
				 && !object_size_variable_offset_p (base)));
	      tree offwhole = wholesize_for_offset (base, off,
						    pt_var_wholesize,
						    object_size_type);
	      if (!offwhole)
		return size_unknown (object_size_type);
	      sz = size_for_offset (vsize, off, offwhole, strict);
	    }
	  else
	    sz = size_for_offset (vsize, off);
	  if (v != pt_var && pt_var_size && TREE_CODE (pt_var) == MEM_REF)
	    {
	      tree sz2 = compute_object_offset (TREE_OPERAND (ptr, 0), pt_var);
	      if (sz2 != error_mark_node)
		{
		  sz2 = size_for_offset (pt_var_size, sz2);
		  sz = size_binop (MIN_EXPR, sz, sz2);
		}
	    }
	  return sz;
	};

      bytes = size_from (var, var_size);
      wholebytes
	= object_size_type & OST_SUBOBJECT ? var_size : pt_var_wholesize;

      /* A variable index can leave the subobject the same way a constant index
	 below its start does above, only at run time, so a dynamic size checks
	 the offset from the subobject then.  If that offset is negative, the
	 size is what's left in the enclosing object as it is for a constant
	 offset.  When the size of that object isn't known, the size is one
	 that no later offset can make too small, as described below.  A
	 negative index that selected the subobject or one containing it, as in
	 &s.m[n][3], leaves the subobject as well, so the offsets of those
	 indexes count too.  The largest of all the offsets in sizetype is
	 above offset_limit when any of them is negative, so a single
	 comparison covers them.  */
      if (var != pt_var
	  && (object_size_type & OST_DYNAMIC)
	  && !(object_size_type & OST_MINIMUM)
	  && !size_unknown_p (bytes, object_size_type))
	{
	  tree below_off = NULL_TREE;
	  tree off = compute_object_offset (TREE_OPERAND (ptr, 0), var);
	  if (off != error_mark_node
	      && TREE_CODE (off) != INTEGER_CST
	      && object_size_index_may_go_below_p (TREE_OPERAND (ptr, 0), var))
	    below_off = fold_convert (sizetype, off);
	  tree outer_off = object_size_outer_index_offset (var, pt_var);
	  if (below_off || outer_off)
	    {
	      tree all_off = below_off;
	      if (outer_off)
		all_off = (below_off
			   ? size_binop (MAX_EXPR, below_off, outer_off)
			   : outer_off);
	      tree below = fold_build2 (GT_EXPR, boolean_type_node, all_off,
					build_int_cstu (sizetype,
							offset_limit));
	      tree whole = (pt_var_size
			    ? size_from (pt_var, pt_var_size)
			    : size_unknown (object_size_type));
	      if (!size_unknown_p (whole, object_size_type))
		{
		  bytes = fold_build3 (COND_EXPR, sizetype, below, whole,
				       bytes);
		  wholebytes = fold_build3 (COND_EXPR, sizetype,
					    unshare_expr (below),
					    unshare_expr (pt_var_size),
					    wholebytes);
		}
	      /* Behind a pointer whose object isn't known, as in &p->a[i].x or
		 &p->a[2].x[n], or one without a single whole size, as when it
		 merges a parameter sized by the access attribute with another
		 object, a negative index leaves nothing that bounds the
		 pointer, so the size has to be unknown then, and stay unknown
		 through later offsets.  A later offset works out
		 MAX (WHOLE, SIZE) + OFF - SIZE, which turns a size and whole
		 size of (size_t) -1 into a tiny size for a negative OFF.  A
		 negative index therefore gives a size of offset_limit in a
		 whole size of (size_t) -1 instead, which puts the pointer in
		 the middle of an object of unlimited size, where any valid
		 offset still leaves more than any object can have.  A
		 non-negative index keeps the member's size, which is never
		 above offset_limit, so the larger of the two makes the choice
		 without a branch.  The size of offset_limit is only for later
		 offsets, so it's flagged to become (size_t) -1 for the
		 user.  */
	      else
		{
		  tree neg = fold_convert (sizetype, below);
		  tree big = size_binop (MULT_EXPR, neg,
					 build_int_cstu (sizetype,
							 offset_limit));
		  tree all = size_binop (MULT_EXPR, unshare_expr (neg),
					 size_unknown (object_size_type));
		  bytes = size_binop (MAX_EXPR, bytes, big);
		  wholebytes = size_binop (MAX_EXPR, wholebytes, all);
		  encoded = size_one_node;
		}
	    }
	}
    }
  else if (!pt_var_size)
    return false;
  else if (TREE_CODE (pt_var) == MEM_REF
	   && (object_size_type & OST_SUBOBJECT)
	   && (object_size_type & OST_MINIMUM))
    {
      /* A bare MEM_REF address, as in &MEM[&obj + 6], doesn't say whether
	 its offset came from a member's address, as in &obj.m + 2, or from
	 arithmetic on the whole object.  Folding produces it from a member's
	 address, and so does IPA-CP when it propagates &p->m for a known P.
	 The size computed above is what's left in the whole object, which can
	 be more than what's left in the member, and a minimum must never be
	 more.  The minimum for the subobject therefore isn't known.  */
      return false;
    }
  else
    {
      bytes = pt_var_size;
      wholebytes = pt_var_wholesize;
    }

  if (!size_unknown_p (bytes, object_size_type)
      && size_valid_p (bytes, object_size_type)
      && !size_unknown_p (wholebytes, object_size_type)
      && size_valid_p (wholebytes, object_size_type))
    {
      *psize = bytes;
      if (pwholesize)
	*pwholesize = wholebytes;
      if (pencoded)
	*pencoded = encoded;
      return true;
    }

  return false;
}

/* Compute __builtin_object_size for a CALL to .ACCESS_WITH_SIZE,
   OBJECT_SIZE_TYPE is the second argument from __builtin_object_size.

   The 2nd, 3rd, and 4th parameters of the call determine the size of
   the CALL:

   2nd argument REF_TO_SIZE: The reference to the size of the object,
   3rd argument TYPE_OF_SIZE + ACCESS_MODE: An integer constant with a pointer
     TYPE.
     The pointee TYPE of this pointer TYPE is the TYPE of the object referenced
	by REF_TO_SIZE.

   4th argument:  The TYPE_SIZE_UNIT of the element TYPE of the array.  */

static tree
access_with_size_object_size (const gcall *call, int object_size_type)
{
  /* If not for dynamic object size, return.  */
  if ((object_size_type & OST_DYNAMIC) == 0)
    return size_unknown (object_size_type);
  gcc_assert (gimple_call_internal_p (call, IFN_ACCESS_WITH_SIZE));

  tree ref_to_size = gimple_call_arg (call, 1);
  tree type = TREE_TYPE (TREE_TYPE (gimple_call_arg (call, 2)));

  /* The 4th argument is the TYPE_SIZE_UNIT for the element of the original
     flexible array.  */
  tree element_size = gimple_call_arg (call, 3);

  tree size = fold_build2 (MEM_REF, type, ref_to_size,
			   build_int_cst (ptr_type_node, 0));

  /* If size is negative value, treat it as zero.  */
  if (!TYPE_UNSIGNED (type))
  {
    tree cond_expr = fold_build2 (LT_EXPR, boolean_type_node,
				  unshare_expr (size), build_zero_cst (type));
    size = fold_build3 (COND_EXPR, type, cond_expr,
			build_zero_cst (type), size);
  }

  size = size_binop (MULT_EXPR,
		     fold_convert (sizetype, size),
		     fold_convert (sizetype, element_size));

  if (!todo)
    todo = TODO_update_ssa_only_virtuals;

  return size;
}

/* Compute __builtin_object_size for CALL, which is a GIMPLE_CALL.
   Handles calls to functions declared with attribute alloc_size.
   OBJECT_SIZE_TYPE is the second argument from __builtin_object_size.
   If unknown, return size_unknown (object_size_type).  */

static tree
alloc_object_size (const gcall *call, int object_size_type)
{
  gcc_assert (is_gimple_call (call));

  tree calltype;
  tree callfn = gimple_call_fndecl (call);
  if (callfn)
    calltype = TREE_TYPE (callfn);
  else
    calltype = gimple_call_fntype (call);

  if (!calltype)
    return size_unknown (object_size_type);

  /* Set to positions of alloc_size arguments.  */
  int arg1 = -1, arg2 = -1;
  tree alloc_size = lookup_attribute ("alloc_size",
				      TYPE_ATTRIBUTES (calltype));
  if (alloc_size && TREE_VALUE (alloc_size))
    {
      tree p = TREE_VALUE (alloc_size);

      arg1 = TREE_INT_CST_LOW (TREE_VALUE (p))-1;
      if (TREE_CHAIN (p))
        arg2 = TREE_INT_CST_LOW (TREE_VALUE (TREE_CHAIN (p)))-1;
    }
  else if (gimple_call_builtin_p (call, BUILT_IN_NORMAL)
	   && callfn
	   && ALLOCA_FUNCTION_CODE_P (DECL_FUNCTION_CODE (callfn)))
    arg1 = 0;

  /* Non-const arguments are OK here, let the caller handle constness.  */
  if (arg1 < 0
      || (unsigned) arg1 >= gimple_call_num_args (call)
      || (arg2 >= 0 && (unsigned) arg2 >= gimple_call_num_args (call)))
    return size_unknown (object_size_type);

  tree targ1 = gimple_call_arg (call, arg1);
  if (!INTEGRAL_TYPE_P (TREE_TYPE (targ1))
      || TYPE_PRECISION (TREE_TYPE (targ1)) > TYPE_PRECISION (sizetype))
    return size_unknown (object_size_type);
  targ1 = fold_convert (sizetype, targ1);
  tree bytes = NULL_TREE;
  if (arg2 >= 0)
    {
      tree targ2 = gimple_call_arg (call, arg2);
      if (!INTEGRAL_TYPE_P (TREE_TYPE (targ2))
	  || TYPE_PRECISION (TREE_TYPE (targ2)) > TYPE_PRECISION (sizetype))
	return size_unknown (object_size_type);
      targ2 = fold_convert (sizetype, targ2);
      bytes = size_binop (MULT_EXPR, targ1, targ2);
    }
  else
    bytes = targ1;

  return bytes ? bytes : size_unknown (object_size_type);
}

/* Compute __builtin_object_size for CALL, which is a call to either
   BUILT_IN_STRDUP or BUILT_IN_STRNDUP; IS_STRNDUP indicates which it is.
   Set *REEXAMINE if the result depends on an SSA name that needs reexamination.
   If unknown, return size_unknown (object_size_type).  */

static tree
strdup_object_size (struct object_size_info *osi, const gcall *call,
		    bool is_strndup, bool *reexamine)
{
  int object_size_type = osi->object_size_type;
  tree src = gimple_call_arg (call, 0);
  tree sz = size_unknown (object_size_type);
  tree n = NULL_TREE;
  /* True if SZ is the object size of SRC, which need not hold a NUL.  */
  bool src_object_size_p = false;
  /* The strndup bound plus one for the NUL, saturated in the type of the
     bound so that it does not wrap around.  */
  tree n1 = NULL_TREE;

  if (is_strndup)
    {
      tree arg = gimple_call_arg (call, 1);
      n = fold_convert (sizetype, arg);
      n1 = fold_convert (sizetype,
			 fold_build2 (MAX_EXPR, TREE_TYPE (arg),
				      fold_build2 (PLUS_EXPR, TREE_TYPE (arg),
						   arg,
						   build_one_cst (TREE_TYPE (arg))),
				      arg));
    }
  /* For strdup, simply emit strlen (SRC) + 1 and let the optimizer fold it the
     way it likes.  */
  else
    {
      tree strlen_fn = builtin_decl_implicit (BUILT_IN_STRLEN);
      if (strlen_fn)
	{
	  sz = fold_build2 (PLUS_EXPR, sizetype, size_one_node,
			    build_call_expr (strlen_fn, 1, src));
	  todo = TODO_update_ssa_only_virtuals;
	}
    }

  /* In all other cases, return the size of SRC since the object size cannot
     exceed that.  We cannot do this for OST_MINIMUM unless SRC points into a
     string constant since otherwise the object size could go all the way down
     to zero.  */
  if (!size_valid_p (sz, object_size_type)
       || size_unknown_p (sz, object_size_type))
    {
      tree wholesrc = NULL_TREE;
      if (TREE_CODE (src) == ADDR_EXPR)
	wholesrc = get_base_address (TREE_OPERAND (src, 0));

      /* If the source points within a string constant, we try to get its
	 length.  */
      if (wholesrc && TREE_CODE (wholesrc) == STRING_CST)
	{
	  tree len = c_strlen (src, 0);
	  if (len)
	    sz = fold_build2 (PLUS_EXPR, sizetype, size_one_node, len);
	}

      /* For maximum estimate, our next best guess is the object size of the
	 source.  The duplicate is a new object with no subobjects of its own,
	 and we don't assume the string ends within a member of SRC's object,
	 so a member of that object doesn't limit the duplicate.  The source can
	 depend on this call through a PHI in a loop, so follow an SSA name with
	 the current walk, which knows the names it's in the middle of.  A
	 nested walk in the same mode doesn't know them and would come back to
	 this call without end.  A walk for a subobject can stay nested since a
	 walk for the whole object never comes back to one.  */
      if (size_unknown_p (sz, object_size_type)
	  && !(object_size_type & OST_MINIMUM))
	{
	  if (TREE_CODE (src) == SSA_NAME && POINTER_TYPE_P (TREE_TYPE (src))
	      && !(object_size_type & OST_SUBOBJECT))
	    {
	      if (osi->pass == 0)
		collect_object_sizes_for (osi, src);
	      sz = object_sizes_get (osi, SSA_NAME_VERSION (src));
	      *reexamine = bitmap_bit_p (osi->reexamine,
					 SSA_NAME_VERSION (src));
	    }
	  else
	    compute_builtin_object_size (src, object_size_type & ~OST_SUBOBJECT,
					 &sz);
	  src_object_size_p = !size_unknown_p (sz, object_size_type);
	}
    }

  /* String duplication allocates at least one byte, so we should never fail
     for OST_MINIMUM.  */
  if ((!size_valid_p (sz, object_size_type)
       || size_unknown_p (sz, object_size_type))
      && (object_size_type & OST_MINIMUM))
    sz = size_one_node;

  if (!n)
    return sz;

  /* Factor in the N.  Here N is the bound passed to strndup, without the
     terminating NUL.  If SZ is the object size of SRC, strndup copies at
     most SZ bytes when N > SZ, and appends a NUL to the N bytes it copies
     otherwise, since SRC need not hold a NUL.  Otherwise SZ already includes
     the NUL of a string, so the result is at most MIN (N, SZ - 1) + 1.
     N1 is N + 1, saturated.  */
  if (src_object_size_p)
    return fold_build3 (COND_EXPR, sizetype,
			fold_build2 (GT_EXPR, boolean_type_node, n, sz),
			unshare_expr (sz), n1);

  tree len = fold_build2 (MINUS_EXPR, sizetype, sz, size_one_node);
  return fold_build2 (PLUS_EXPR, sizetype,
		      fold_build2 (MIN_EXPR, sizetype, n, len), size_one_node);
}

/* If object size is propagated from one of function's arguments directly
   to its return value, return that argument for GIMPLE_CALL statement CALL.
   Otherwise return NULL.  */

static tree
pass_through_call (const gcall *call)
{
  unsigned rf = gimple_call_return_flags (call);
  if (rf & ERF_RETURNS_ARG)
    {
      unsigned argnum = rf & ERF_RETURN_ARG_MASK;
      if (argnum < gimple_call_num_args (call))
	return gimple_call_arg (call, argnum);
    }

  /* __builtin_assume_aligned is intentionally not marked RET1.  */
  if (gimple_call_builtin_p (call, BUILT_IN_ASSUME_ALIGNED))
    return gimple_call_arg (call, 0);

  return NULL_TREE;
}

/* Emit PHI nodes for size expressions.  ENCODED is the flag for SIZE,
   which needs a PHI node of its own when it's a TREE_VEC.  */

static void
emit_phi_nodes (gimple *stmt, tree size, tree wholesize, tree encoded)
{
  tree phires;
  gphi *wholephi = NULL, *encphi = NULL;

  if (wholesize != size)
    {
      phires = TREE_VEC_ELT (wholesize, TREE_VEC_LENGTH (wholesize) - 1);
      wholephi = create_phi_node (phires, gimple_bb (stmt));
    }

  if (encoded && TREE_CODE (encoded) == TREE_VEC)
    {
      phires = TREE_VEC_ELT (encoded, TREE_VEC_LENGTH (encoded) - 1);
      encphi = create_phi_node (phires, gimple_bb (stmt));
    }

  phires = TREE_VEC_ELT (size, TREE_VEC_LENGTH (size) - 1);
  gphi *phi = create_phi_node (phires, gimple_bb (stmt));
  gphi *obj_phi = as_a <gphi *> (stmt);

  gcc_checking_assert (TREE_CODE (wholesize) == TREE_VEC);
  gcc_checking_assert (TREE_CODE (size) == TREE_VEC);

  for (unsigned i = 0; i < gimple_phi_num_args (stmt); i++)
    {
      gimple_seq seq = NULL;
      tree wsz = TREE_VEC_ELT (wholesize, i);
      tree sz = TREE_VEC_ELT (size, i);

      /* If we built an expression, we will need to build statements
	 and insert them on the edge right away.  */
      if (TREE_CODE (wsz) != SSA_NAME)
	wsz = force_gimple_operand (wsz, &seq, true, NULL);
      if (TREE_CODE (sz) != SSA_NAME)
	{
	  gimple_seq s;
	  sz = force_gimple_operand (sz, &s, true, NULL);
	  gimple_seq_add_seq (&seq, s);
	}
      tree enc = encphi ? TREE_VEC_ELT (encoded, i) : NULL_TREE;
      if (enc && TREE_CODE (enc) != SSA_NAME)
	{
	  gimple_seq s;
	  enc = force_gimple_operand (enc, &s, true, NULL);
	  gimple_seq_add_seq (&seq, s);
	}

      if (seq)
	gsi_insert_seq_on_edge (gimple_phi_arg_edge (obj_phi, i), seq);

      if (wholephi)
	add_phi_arg (wholephi, wsz,
		     gimple_phi_arg_edge (obj_phi, i),
		     gimple_phi_arg_location (obj_phi, i));

      add_phi_arg (phi, sz,
		   gimple_phi_arg_edge (obj_phi, i),
		   gimple_phi_arg_location (obj_phi, i));

      if (encphi)
	add_phi_arg (encphi, enc,
		     gimple_phi_arg_edge (obj_phi, i),
		     gimple_phi_arg_location (obj_phi, i));
    }
}

/* Descend through EXPR and return size_unknown if it uses any SSA variable
   object_size_set or object_size_set_temp generated, which turned out to be
   size_unknown, as noted in UNKNOWNS.  */

static tree
propagate_unknowns (object_size_info *osi, tree expr, bitmap unknowns)
{
  int object_size_type = osi->object_size_type;

  switch (TREE_CODE (expr))
    {
    case SSA_NAME:
      if (bitmap_bit_p (unknowns, SSA_NAME_VERSION (expr)))
	return size_unknown (object_size_type);
      return expr;

    case MIN_EXPR:
    case MAX_EXPR:
	{
	  tree res = propagate_unknowns (osi, TREE_OPERAND (expr, 0),
					 unknowns);
	  if (size_unknown_p (res, object_size_type))
	    return res;

	  res = propagate_unknowns (osi, TREE_OPERAND (expr, 1), unknowns);
	  if (size_unknown_p (res, object_size_type))
	    return res;

	  return expr;
	}
    case MODIFY_EXPR:
	{
	  tree res = propagate_unknowns (osi, TREE_OPERAND (expr, 1),
					 unknowns);
	  if (size_unknown_p (res, object_size_type))
	    return res;
	  return expr;
	}
    case COND_EXPR:
	{
	  /* The arms are enough since the condition of a size can only use a
	     name that one of the arms uses too.  */
	  tree res = propagate_unknowns (osi, TREE_OPERAND (expr, 1), unknowns);
	  if (size_unknown_p (res, object_size_type))
	    return res;

	  res = propagate_unknowns (osi, TREE_OPERAND (expr, 2), unknowns);
	  if (size_unknown_p (res, object_size_type))
	    return res;

	  return expr;
	}
    case TREE_VEC:
      for (int i = 0; i < TREE_VEC_LENGTH (expr); i++)
	{
	  tree res = propagate_unknowns (osi, TREE_VEC_ELT (expr, i),
					 unknowns);
	  if (size_unknown_p (res, object_size_type))
	    return res;
	}
      return expr;
    case PLUS_EXPR:
    case MINUS_EXPR:
	{
	  tree res = propagate_unknowns (osi, TREE_OPERAND (expr, 0),
					 unknowns);
	  if (size_unknown_p (res, object_size_type))
	    return res;

	  return expr;
	}
    default:
      return expr;
    }
}

/* Walk through size expressions that need reexamination and generate
   statements for them.  */

static void
gimplify_size_expressions (object_size_info *osi)
{
  int object_size_type = osi->object_size_type;
  bitmap_iterator bi;
  unsigned int i;
  bool changed;

  /* Step 1: Propagate unknowns into expressions.  */
  bitmap reexamine = BITMAP_ALLOC (NULL);
  bitmap_copy (reexamine, osi->reexamine);
  bitmap unknowns = BITMAP_ALLOC (NULL);
  do
    {
      changed = false;
      EXECUTE_IF_SET_IN_BITMAP (reexamine, 0, i, bi)
	{
	  object_size cur = object_sizes_get_raw (osi, i);

	  if (size_unknown_p (propagate_unknowns (osi, cur.size, unknowns),
			      object_size_type)
	      || size_unknown_p (propagate_unknowns (osi, cur.wholesize,
						     unknowns),
				 object_size_type)
	      || (cur.encoded
		  && size_unknown_p (propagate_unknowns (osi, cur.encoded,
							 unknowns),
				     object_size_type)))
	    {
	      /* Record the SSAs we're overwriting to propagate the
		 unknowns.  The size of a pointer below an object is zero even
		 if the size of the object is unknown.  */
	      tree oldval = object_sizes_get (osi, i);
	      tree old_wholeval = object_sizes_get (osi, i, true);

	      if (TREE_CODE (oldval) == SSA_NAME)
		bitmap_set_bit (unknowns, SSA_NAME_VERSION (oldval));
	      if (TREE_CODE (old_wholeval) == SSA_NAME)
		bitmap_set_bit (unknowns, SSA_NAME_VERSION (old_wholeval));
	      /* The flag can be the name of another variable, so only take
		 the one this variable defines.  */
	      if (cur.encoded && (TREE_CODE (cur.encoded) == MODIFY_EXPR
				  || TREE_CODE (cur.encoded) == TREE_VEC))
		{
		  tree old_encoded = object_sizes_get_encoded (osi, i);
		  bitmap_set_bit (unknowns, SSA_NAME_VERSION (old_encoded));
		}
	      object_sizes_initialize (osi, i,
				       size_unknown (object_size_type),
				       size_unknown (object_size_type));
	      bitmap_clear_bit (osi->reexamine, i);
	      changed = true;
	    }
	}
      bitmap_copy (reexamine, osi->reexamine);
    }
  while (changed);

  /* Release all unknowns.  */
  EXECUTE_IF_SET_IN_BITMAP (unknowns, 0, i, bi)
    release_ssa_name (ssa_name (i));

  BITMAP_FREE (unknowns);
  BITMAP_FREE (reexamine);

  /* Expand all size expressions to put their definitions close to the objects
     for which size is being computed.  */
  EXECUTE_IF_SET_IN_BITMAP (osi->reexamine, 0, i, bi)
    {
      gimple_seq seq = NULL;
      object_size osize = object_sizes_get_raw (osi, i);

      gimple *stmt = SSA_NAME_DEF_STMT (ssa_name (i));
      enum gimple_code code = gimple_code (stmt);

      /* PHI nodes need special attention, unless the size of what they merge
	 comes from how far it is from a single pointer.  */
      if (code == GIMPLE_PHI && TREE_CODE (osize.size) == TREE_VEC)
	emit_phi_nodes (stmt, osize.size, osize.wholesize, osize.encoded);
      else
	{
	  tree size_expr = NULL_TREE;

	  /* Bundle wholesize in with the size to gimplify if needed.  */
	  if (osize.wholesize != osize.size
	      && !size_usable_p (osize.wholesize))
	    size_expr = size_binop (COMPOUND_EXPR,
				    osize.wholesize,
				    osize.size);
	  else if (!size_usable_p (osize.size))
	    size_expr = osize.size;
	  if (osize.encoded && !size_usable_p (osize.encoded))
	    size_expr = size_binop (COMPOUND_EXPR, osize.encoded,
				    size_expr ? size_expr : osize.size);

	  if (size_expr)
	    {
	      gimple_stmt_iterator gsi;
	      if (code == GIMPLE_NOP)
		gsi = gsi_start_bb (single_succ (ENTRY_BLOCK_PTR_FOR_FN (cfun)));
	      else if (code == GIMPLE_PHI)
		gsi = gsi_after_labels (gimple_bb (stmt));
	      else
		gsi = gsi_for_stmt (stmt);

	      force_gimple_operand (size_expr, &seq, true, NULL);
	      gsi_insert_seq_before (&gsi, seq, GSI_CONTINUE_LINKING);
	    }
	}

      /* We're done, so replace the MODIFY_EXPRs with the SSA names.  */
      object_sizes_initialize (osi, i,
			       object_sizes_get (osi, i),
			       object_sizes_get (osi, i, true),
			       object_sizes_get_encoded (osi, i));
    }
}

/* Return SIZE for OBJECT_SIZE_TYPE as the user sees it.  ENCODED is the flag
   that tells whether SIZE may be an encoding of a pointer outside of its
   subobject, which only exists for later offsets and turns into the unknown
   size of (size_t) -1 here.  Where a size gets flagged, an encoding is never
   below offset_limit and any other size is, so the flag and the size tell
   which one it is at run time.  */

static tree
object_size_decode (int object_size_type, tree size, tree encoded)
{
  if (!object_size_encodes_p (object_size_type)
      || !encoded
      || integer_zerop (encoded)
      || size_unknown_p (size, object_size_type))
    return size;

  tree enc = fold_build2 (GE_EXPR, boolean_type_node, size,
			  build_int_cstu (sizetype, offset_limit));
  enc = size_binop (MULT_EXPR, unshare_expr (encoded),
		    fold_convert (sizetype, enc));
  return size_binop (BIT_IOR_EXPR, unshare_expr (size),
		     size_binop (MINUS_EXPR, size_zero_node, enc));
}

/* Compute __builtin_object_size value for PTR and set *PSIZE to
   the resulting value.  If the declared object is known and PDECL
   is nonnull, sets *PDECL to the object's DECL.  OBJECT_SIZE_TYPE
   is the second argument   to __builtin_object_size.  If PWHOLESIZE
   is nonnull, set *PWHOLESIZE to the size of the whole object when
   it's known, or to unknown otherwise.
   Returns true on success and false when the object size could not
   be determined.  */

bool
compute_builtin_object_size (tree ptr, int object_size_type,
			     tree *psize, tree *pwholesize)
{
  gcc_assert (object_size_type >= 0 && object_size_type < OST_END);

  /* Set to unknown and overwrite just before returning if the size
     could be determined.  */
  *psize = size_unknown (object_size_type);
  if (pwholesize)
    *pwholesize = size_unknown (object_size_type);

  if (! offset_limit)
    init_offset_limit ();

  if (TREE_CODE (ptr) == ADDR_EXPR)
    {
      tree encoded;
      bool ret = addr_object_size (NULL, ptr, object_size_type, psize,
				   pwholesize, &encoded);
      *psize = object_size_decode (object_size_type, *psize, encoded);
      return ret;
    }

  if (TREE_CODE (ptr) != SSA_NAME
      || !POINTER_TYPE_P (TREE_TYPE (ptr)))
      return false;

  if (computed[object_size_type] == NULL)
    {
      if (optimize || object_size_type & OST_SUBOBJECT)
	return false;

      /* When not optimizing, rather than failing, make a small effort
	 to determine the object size without the full benefit of
	 the (costly) computation below.  */
      auto *def = dyn_cast<gassign *> (SSA_NAME_DEF_STMT (ptr));
      if (def)
	{
	  tree_code code = gimple_assign_rhs_code (def);
	  if (code == POINTER_PLUS_EXPR)
	    {
	      tree offset = gimple_assign_rhs2 (def);
	      ptr = gimple_assign_rhs1 (def);

	      if (((object_size_type & OST_DYNAMIC)
		   || (tree_fits_shwi_p (offset)
		       && compare_tree_int (offset, offset_limit) <= 0))
		  && compute_builtin_object_size (ptr, object_size_type,
						  psize))
		{
		  *psize = size_for_offset (*psize, offset);
		  return true;
		}
	    }
	}
      return false;
    }

  struct object_size_info osi;
  osi.object_size_type = object_size_type;
  if (!bitmap_bit_p (computed[object_size_type], SSA_NAME_VERSION (ptr)))
    {
      bitmap_iterator bi;
      unsigned int i;

      object_sizes_grow (object_size_type);
      if (dump_file)
	{
	  fprintf (dump_file, "Computing %s %s%sobject size for ",
		   (object_size_type & OST_MINIMUM) ? "minimum" : "maximum",
		   (object_size_type & OST_DYNAMIC) ? "dynamic " : "",
		   (object_size_type & OST_SUBOBJECT) ? "sub" : "");
	  print_generic_expr (dump_file, ptr, dump_flags);
	  fprintf (dump_file, ":\n");
	}

      osi.visited = BITMAP_ALLOC (NULL);
      osi.reexamine = BITMAP_ALLOC (NULL);

      if (!(object_size_type & OST_DYNAMIC))
	{
	  osi.depths = NULL;
	  osi.stack = NULL;
	  osi.tos = NULL;
	}

      /* First pass: walk UD chains, compute object sizes that can be computed.
	 osi.reexamine bitmap at the end will contain versions of SSA_NAMES
	 that need to be reexamined.  For both static and dynamic size
	 computation, reexamination is for propagation across dependency loops.
	 The dynamic case has the additional use case where the computed
	 expression needs to be gimplified.  */
      osi.pass = 0;
      osi.changed = false;
      collect_object_sizes_for (&osi, ptr);

      if (object_size_type & OST_DYNAMIC)
	{
	  osi.pass = 1;
	  gimplify_size_expressions (&osi);
	  bitmap_clear (osi.reexamine);
	}

      /* Second pass: keep recomputing object sizes of variables
	 that need reexamination, until no object sizes are
	 increased or all object sizes are computed.  */
      if (! bitmap_empty_p (osi.reexamine))
	{
	  bitmap reexamine = BITMAP_ALLOC (NULL);

	  /* If looking for minimum instead of maximum object size,
	     detect cases where a pointer is increased in a loop.
	     Although even without this detection pass 2 would eventually
	     terminate, it could take a long time.  If a pointer is
	     increasing this way, we need to assume 0 object size.
	     E.g. p = &buf[0]; while (cond) p = p + 4;  */
	  if (object_size_type & OST_MINIMUM)
	    {
	      osi.depths = XCNEWVEC (unsigned int, num_ssa_names);
	      osi.stack = XNEWVEC (unsigned int, num_ssa_names);
	      osi.tos = osi.stack;
	      osi.pass = 1;
	      /* collect_object_sizes_for is changing
		 osi.reexamine bitmap, so iterate over a copy.  */
	      bitmap_copy (reexamine, osi.reexamine);
	      EXECUTE_IF_SET_IN_BITMAP (reexamine, 0, i, bi)
		if (bitmap_bit_p (osi.reexamine, i))
		  check_for_plus_in_loops (&osi, ssa_name (i));

	      free (osi.depths);
	      osi.depths = NULL;
	      free (osi.stack);
	      osi.stack = NULL;
	      osi.tos = NULL;
	    }

	  do
	    {
	      osi.pass = 2;
	      osi.changed = false;
	      /* collect_object_sizes_for is changing
		 osi.reexamine bitmap, so iterate over a copy.  */
	      bitmap_copy (reexamine, osi.reexamine);
	      EXECUTE_IF_SET_IN_BITMAP (reexamine, 0, i, bi)
		if (bitmap_bit_p (osi.reexamine, i))
		  {
		    collect_object_sizes_for (&osi, ssa_name (i));
		    if (dump_file && (dump_flags & TDF_DETAILS))
		      {
			fprintf (dump_file, "Reexamining ");
			print_generic_expr (dump_file, ssa_name (i),
					    dump_flags);
			fprintf (dump_file, "\n");
		      }
		  }
	    }
	  while (osi.changed);

	  BITMAP_FREE (reexamine);
	}
      EXECUTE_IF_SET_IN_BITMAP (osi.reexamine, 0, i, bi)
	bitmap_set_bit (computed[object_size_type], i);

      /* Debugging dumps.  */
      if (dump_file)
	{
	  EXECUTE_IF_SET_IN_BITMAP (osi.visited, 0, i, bi)
	    if (!object_sizes_unknown_p (object_size_type, i))
	      {
		print_generic_expr (dump_file, ssa_name (i),
				    dump_flags);
		fprintf (dump_file,
			 ": %s %s%sobject size ",
			 ((object_size_type & OST_MINIMUM) ? "minimum"
			  : "maximum"),
			 (object_size_type & OST_DYNAMIC) ? "dynamic " : "",
			 (object_size_type & OST_SUBOBJECT) ? "sub" : "");
		print_generic_expr (dump_file, object_sizes_get (&osi, i),
				    dump_flags);
		fprintf (dump_file, "\n");
	      }
	}

      BITMAP_FREE (osi.reexamine);
      BITMAP_FREE (osi.visited);
    }

  *psize = object_sizes_get (&osi, SSA_NAME_VERSION (ptr));
  if (pwholesize)
    *pwholesize = object_sizes_get (&osi, SSA_NAME_VERSION (ptr), true);
  bool known = !size_unknown_p (*psize, object_size_type);
  tree encoded = object_sizes_get_encoded (&osi, SSA_NAME_VERSION (ptr));
  *psize = object_size_decode (object_size_type, *psize, encoded);
  return known;
}

/* Compute object_sizes for PTR, defined to VALUE, which is not an SSA_NAME.  */

static void
expr_object_size (struct object_size_info *osi, tree ptr, tree value)
{
  int object_size_type = osi->object_size_type;
  unsigned int varno = SSA_NAME_VERSION (ptr);
  tree bytes, wholesize, encoded = NULL_TREE;

  gcc_assert (!object_sizes_unknown_p (object_size_type, varno));
  gcc_assert (osi->pass == 0);

  if (TREE_CODE (value) == WITH_SIZE_EXPR)
    value = TREE_OPERAND (value, 0);

  /* Pointer variables should have been handled by merge_object_sizes.  */
  gcc_assert (TREE_CODE (value) != SSA_NAME
	      || !POINTER_TYPE_P (TREE_TYPE (value)));

  if (TREE_CODE (value) == ADDR_EXPR)
    addr_object_size (osi, value, object_size_type, &bytes, &wholesize,
		      &encoded);
  else
    bytes = wholesize = size_unknown (object_size_type);

  object_sizes_set (osi, varno, bytes, wholesize, encoded);
}


/* Compute object_sizes for PTR, defined to the result of a call.  Return true
   if the object size might need reexamination later on.  */

static bool
call_object_size (struct object_size_info *osi, tree ptr, gcall *call)
{
  int object_size_type = osi->object_size_type;
  unsigned int varno = SSA_NAME_VERSION (ptr);
  tree bytes = NULL_TREE;
  bool reexamine = false;

  gcc_assert (is_gimple_call (call));

  gcc_assert (!object_sizes_unknown_p (object_size_type, varno));

  bool is_strdup = gimple_call_builtin_p (call, BUILT_IN_STRDUP);
  bool is_strndup = gimple_call_builtin_p (call, BUILT_IN_STRNDUP);
  bool is_access_with_size
	 = gimple_call_internal_p (call, IFN_ACCESS_WITH_SIZE);
  /* Only string duplication depends on the size of another SSA name.  */
  gcc_assert (osi->pass == 0 || is_strdup || is_strndup);
  if (is_strdup || is_strndup)
    bytes = strdup_object_size (osi, call, is_strndup, &reexamine);
  else if (is_access_with_size)
    bytes = access_with_size_object_size (call, object_size_type);
  else
    bytes = alloc_object_size (call, object_size_type);

  if (!size_valid_p (bytes, object_size_type))
    bytes = size_unknown (object_size_type);

  if (object_sizes_set (osi, varno, bytes, bytes))
    osi->changed = true;

  return reexamine;
}


/* Compute object_sizes for PTR, defined to an unknown value.  */

static void
unknown_object_size (struct object_size_info *osi, tree ptr)
{
  int object_size_type = osi->object_size_type;
  unsigned int varno = SSA_NAME_VERSION (ptr);

  gcc_checking_assert (!object_sizes_unknown_p (object_size_type, varno));
  gcc_checking_assert (osi->pass == 0);
  tree bytes = size_unknown (object_size_type);

  object_sizes_set (osi, varno, bytes, bytes);
}


/* Merge object sizes of ORIG + OFFSET into DEST.  Return true if
   the object size might need reexamination later.  */

static bool
merge_object_sizes (struct object_size_info *osi, tree dest, tree orig)
{
  int object_size_type = osi->object_size_type;
  unsigned int varno = SSA_NAME_VERSION (dest);
  tree orig_bytes, wholesize;

  if (object_sizes_unknown_p (object_size_type, varno))
    return false;

  if (osi->pass == 0)
    collect_object_sizes_for (osi, orig);

  orig_bytes = object_sizes_get (osi, SSA_NAME_VERSION (orig));
  wholesize = object_sizes_get (osi, SSA_NAME_VERSION (orig), true);
  tree encoded = object_sizes_get_encoded (osi, SSA_NAME_VERSION (orig));

  if (object_sizes_set (osi, varno, orig_bytes, wholesize, encoded))
    osi->changed = true;

  return bitmap_bit_p (osi->reexamine, SSA_NAME_VERSION (orig));
}


/* Return true if BLOCK is in the body of an inlined function.  */

static bool
object_size_inlined_block_p (tree block)
{
  for (; block && TREE_CODE (block) == BLOCK;
       block = BLOCK_SUPERCONTEXT (block))
    if (inlined_function_outer_scope_p (block))
      return true;

  return false;
}

/* Return true if the offset in STMT may come from several pointer steps folded
   together, e.g., Linux's container_of, a member access and a step turned into
   a single positive offset.  Such an offset can look like it leaves a subobject
   when none of the steps in the source do.  The early pass runs before a
   function's own statements are optimized, so only a statement from an inlined
   function can be folded by then, since the inlined body already went through
   the optimizations of its own function.  That includes a copy or a merge of
   the pointer that the inlined function was given, since the steps to a member
   can fold to no offset at all.  Any statement can be folded after that,
   whether or not its offset is constant, and nothing in the statement tells a
   folded offset from one straight from the source.  An offset from the source
   that really leaves the subobject is left to the cap the early pass computed
   from before the folding.  For __builtin_dynamic_object_size with an offset
   that isn't constant, that cap is the dynamic size of the subobject, which the
   early pass computes when the offset comes from the function's own body.
   Otherwise, such an offset falls back to the bound of the enclosing object,
   since a size of 0 would abort valid code.  */

static bool
object_size_offset_folded_p (gimple *stmt)
{
  if (!object_sizes_early)
    return true;

  /* A PHI has no block of its own, but the locations of its arguments do.  */
  if (gphi *phi = dyn_cast <gphi *> (stmt))
    {
      for (unsigned i = 0; i < gimple_phi_num_args (phi); i++)
	{
	  location_t loc = gimple_phi_arg_location (phi, i);
	  if (object_size_inlined_block_p (LOCATION_BLOCK (loc)))
	    return true;
	}
      return false;
    }

  /* Lowering gives each of the function's own statements a block.  The inliner
     adds the copy of a returned value without one.  */
  tree block = gimple_block (stmt);
  return !block || object_size_inlined_block_p (block);
}

/* The largest of the subobjects that OP0 may point into has WHOLESIZE bytes.
   Return true if all of them have that size, and set *MINBYTES to the minimum
   subobject size of OP0 if MINBYTES isn't null.  */

static bool
subobjects_have_size_p (tree op0, tree wholesize, tree *minbytes = NULL)
{
  tree bytes, minwhole;
  compute_builtin_object_size (op0, OST_SUBOBJECT | OST_MINIMUM, &bytes,
			       &minwhole);
  if (minbytes)
    *minbytes = bytes;
  return (!size_unknown_p (minwhole, OST_MINIMUM)
	  && tree_int_cst_equal (minwhole, wholesize));
}

/* OP0 has a static maximum subobject size in a subobject of WHOLESIZE bytes,
   whose end is TOP bytes from its start, and OP0 + OP1 stays in the subobject
   for that size.  The maximum size belongs to the pointer closest to the start
   of the subobject though, out of all the pointers OP0 may come from.  Return
   true if OP0 + OP1 stays in the subobject for the pointer closest to the end
   too, which is the one with the minimum size.  This requires all of the
   subobjects to have the same size.  */

static bool
offset_stays_in_subobject_p (tree op0, tree op1, tree wholesize, tree top)
{
  tree minbytes;
  if (!subobjects_have_size_p (op0, wholesize, &minbytes))
    return false;

  tree end = size_binop (MINUS_EXPR, top, minbytes);
  end = size_binop (PLUS_EXPR, end, fold_convert (sizetype, op1));
  return tree_int_cst_lt (end, top);
}

/* OP0 has a maximum subobject size of *PBYTES in a subobject of *PWHOLESIZE
   bytes.  If OP0 + OP1 lands outside of the subobject, e.g., Linux's
   container_of on a member, then the subobject says nothing about it and the
   only upper bound left comes from the enclosing object.  Update *PBYTES and
   *PWHOLESIZE to account for this and return true, or return false if OP0 + OP1
   is known to stay in the subobject.  Landing past the end of the subobject
   only counts when the offset is FOLDED, since an offset straight from the
   source really does overflow the subobject there.  LEFT tells that OP1 is the
   sum of several steps and that the pointer was outside of the subobject before
   the last one, so it counts as outside wherever it lands.  *PENCODED is the
   flag that tells whether *PBYTES may be an encoding, which is updated along
   with it.  */

static bool
size_outside_subobject (int object_size_type, tree op0, tree op1, bool folded,
			bool left, tree *pbytes, tree *pwholesize,
			tree *pencoded)
{
  bool dynamic = (object_size_type & OST_DYNAMIC) != 0;
  tree bytes = *pbytes;
  tree wholesize = *pwholesize;

  /* This is the same net offset as in size_for_offset.  */
  tree top = size_binop (MAX_EXPR, wholesize, bytes);
  tree net = fold_build2 (PLUS_EXPR, sizetype, top,
			  fold_convert (sizetype, op1));
  net = fold_build2 (MINUS_EXPR, sizetype, net, bytes);

  /* A net offset that wrapped around is larger than any valid one, so comparing
     against the end of the subobject also catches an offset below its
     start.  */
  tree outside = (left
		  ? boolean_true_node
		  : folded
		  ? fold_build2 (GE_EXPR, boolean_type_node, net, top)
		  : fold_build2 (GT_EXPR, boolean_type_node, net,
				 build_int_cstu (sizetype, offset_limit)));

  /* The net offset of a static pair merged from several pointers is meaningless
     and may look like it stays in the subobject when it doesn't for the pointer
     actually used, unless the minimum size can prove otherwise.  A folded
     offset needs that proof as well, since a pointer stepped in a loop can have
     any position in its subobject even without a merge.  */
  if (integer_zerop (outside)
      && (dynamic
	  || (!folded && !object_size_merged_p (op0))
	  || offset_stays_in_subobject_p (op0, op1, wholesize, top)))
    return false;

  tree sz, whole;
  compute_builtin_object_size (op0, object_size_type & ~OST_SUBOBJECT, &sz,
			       &whole);
  bool known = !size_unknown_p (sz, object_size_type);
  if (size_unknown_p (whole, object_size_type))
    whole = sz;

  /* There's nothing around a subobject that is the whole object.  The largest
     subobject that a merged pointer may point to can be a whole object while
     the pointer actually used is in a smaller one with more around it, so this
     takes all of the subobjects having the same size.  */
  if (known
      && operand_equal_p (whole, wholesize, 0)
      && (dynamic
	  || !object_size_merged_p (op0)
	  || subobjects_have_size_p (op0, wholesize)))
    return false;

  /* When only some of the pointers that OP0 may come from have an open start,
     the enclosing object's size is unknown at a negative offset, so treat it
     like an unknown enclosing object.  */
  tree offwhole = (known
		   ? wholesize_for_offset (op0, op1, whole, object_size_type)
		   : NULL_TREE);
  if (known && !offwhole)
    {
      known = false;
      sz = whole = size_unknown (object_size_type);
    }

  /* A static maximum goes easy on a negative offset here, like the whole object
     case in plus_stmt_object_size does.  */
  tree res = known ? size_for_offset (sz, op1, offwhole, dynamic) : sz;

  if (!dynamic || integer_onep (outside))
    {
      *pbytes = res;
      *pwholesize = whole;
      *pencoded = NULL_TREE;
      return true;
    }

  /* Only the run time can tell, so pick between the two results without a
     branch: the size for the subobject is 0 whenever OUTSIDE holds.  The whole
     size stays that of the subobject when the enclosing object is known, since
     size_for_offset uses the larger of the size and the whole size, which
     still leaves the right result for further offsets in both cases.  */
  if (known)
    {
      *pbytes = size_binop (PLUS_EXPR, size_for_offset (bytes, op1, wholesize),
			    size_binop (MULT_EXPR,
					fold_convert (sizetype, outside), res));
      return true;
    }

  /* An unknown enclosing object's size of (size_t) -1 doesn't work that way:
     in the subobject's whole size, it puts the pointer at the start of an
     object of that size, where a later negative offset wraps the size around
     to a tiny one.  A pointer below the subobject gets a size of offset_limit
     in a whole size of (size_t) -1 instead, which leaves more than any object
     can have after any valid offset.  A pointer past the end of the subobject
     needs at least as much, but a later offset may step it back into the
     subobject, as a loop or a chain of folded offsets can, where the size of
     the subobject bounds it again.  Such a pointer gets offset_limit plus the
     size of the subobject, in a whole size that's larger by its net offset
     from the start of the subobject.  The next offset then finds the end of
     the subobject at the size minus offset_limit, and the same net offset as
     for a pointer inside the subobject, so a pointer back inside gets exactly
     what's left of the subobject.  For any other pointer, the size minus
     offset_limit wraps around to more than the larger of the size and the
     whole size, so the smaller of the two is the end of the subobject in both
     cases.  A pointer below the subobject, with its size of offset_limit,
     reads as being past the end of a subobject of size 0, which keeps it
     outside for good.  Only a pointer further past the end of the subobject
     than any object reaches can wrap the new whole size around.  An offset
     that isn't folded only takes the pointer outside when it lands below the
     subobject or when an earlier folded offset already took it outside, which
     a size of at least offset_limit tells.  Landing at or past the end of the
     subobject from inside it leaves a size of 0 instead, as it does with a
     known enclosing object.  These encodings are only for later offsets, so
     a size of at least offset_limit is flagged to become (size_t) -1 for the
     user.  A pointer that stays inside gets less than its subobject's size,
     which is below offset_limit, so the flag only catches encodings.  */
  tree limit = build_int_cstu (sizetype, offset_limit);
  tree shift = fold_build2 (MINUS_EXPR, sizetype, bytes, limit);
  tree end = size_binop (MIN_EXPR, unshare_expr (top), shift);
  tree sub = size_binop (MIN_EXPR, wholesize, unshare_expr (shift));
  tree out = fold_convert (sizetype,
			   fold_build2 (GE_EXPR, boolean_type_node,
					unshare_expr (net), end));
  if (!folded)
    {
      tree was = fold_build2 (GE_EXPR, boolean_type_node,
			      unshare_expr (bytes), limit);
      was = size_binop (MAX_EXPR, fold_convert (sizetype, was),
			fold_convert (sizetype, unshare_expr (outside)));
      out = size_binop (MULT_EXPR, out, was);
    }
  tree below = fold_convert (sizetype,
			     fold_build2 (GT_EXPR, boolean_type_node,
					  unshare_expr (net), limit));
  below = size_binop (MULT_EXPR, unshare_expr (out), below);
  tree past = size_binop (MINUS_EXPR, unshare_expr (out),
			  unshare_expr (below));
  tree inner = size_binop (MINUS_EXPR,
			   size_binop (MAX_EXPR, unshare_expr (end),
				       unshare_expr (net)),
			   unshare_expr (net));
  *pbytes = size_binop (PLUS_EXPR, inner,
			size_binop (PLUS_EXPR,
				    size_binop (MULT_EXPR,
						unshare_expr (out), limit),
				    size_binop (MULT_EXPR,
						unshare_expr (past),
						unshare_expr (end))));
  tree at = fold_build2 (PLUS_EXPR, sizetype, limit, unshare_expr (end));
  at = fold_build2 (PLUS_EXPR, sizetype, at, unshare_expr (net));
  tree all = size_binop (MULT_EXPR, below, size_unknown (object_size_type));
  *pwholesize = size_binop (MAX_EXPR, size_binop (MAX_EXPR, sub, all),
			    size_binop (MULT_EXPR, past, at));
  *pencoded = size_one_node;
  return true;
}

/* If STMT moves a pointer, copies it or passes it through a call that returns
   its argument, return that pointer and set *OFF to the offset of the result
   from it, which is 0 unless STMT moves it.  Otherwise, return NULL_TREE and
   set *OFF to 0.  */

static tree
object_size_step_base (gimple *stmt, tree *off)
{
  tree base = NULL_TREE;

  *off = size_zero_node;
  if (gcall *call = dyn_cast <gcall *> (stmt))
    base = pass_through_call (call);
  else if (gimple_assign_single_p (stmt) || gimple_assign_unary_nop_p (stmt))
    base = gimple_assign_rhs1 (stmt);
  else if (is_gimple_assign (stmt)
	   && gimple_assign_rhs_code (stmt) == POINTER_PLUS_EXPR)
    {
      *off = gimple_assign_rhs2 (stmt);
      return gimple_assign_rhs1 (stmt);
    }

  return (base
	  && TREE_CODE (base) == SSA_NAME
	  && POINTER_TYPE_P (TREE_TYPE (base))
	  ? base : NULL_TREE);
}

/* If PTR is the result of a step or a copy that can be summed up with the steps
   around it, return the pointer that it comes from and set *OFF to the offset
   of PTR from there.  Otherwise, return NULL_TREE.  In the early pass, that
   takes a statement in the function's own body, since one from an inlined
   function may be folded.  */

static tree
object_size_plain_step (tree ptr, tree *off)
{
  if (TREE_CODE (ptr) != SSA_NAME)
    return NULL_TREE;

  gimple *stmt = SSA_NAME_DEF_STMT (ptr);
  if (object_sizes_early && object_size_offset_folded_p (stmt))
    return NULL_TREE;

  return object_size_step_base (stmt, off);
}

/* If PTR is the result of a PHI whose arguments can be summed up with the steps
   around it in the same way, return the PHI.  */

static gphi *
object_size_plain_phi (tree ptr)
{
  if (TREE_CODE (ptr) != SSA_NAME)
    return NULL;

  gphi *phi = dyn_cast <gphi *> (SSA_NAME_DEF_STMT (ptr));
  if (phi && object_sizes_early && object_size_offset_folded_p (phi))
    return NULL;

  return phi;
}

/* Where a pointer is on at least one of the paths to it: below the start of the
   subobject that the steps to it start in, or possibly below since a step back
   took it to a place that isn't known, past the end of the subobject through
   constant steps or right at the end.  STEPS_LEFT means that the pointer has
   left the subobject for good.  */

enum steps_flags
{
  STEPS_BELOW = 1,
  STEPS_PAST = 2,
  STEPS_END = 4,
  STEPS_LEFT = 8
};

/* What object_size_steps_start found out about a pointer.  START is where the
   steps that lead to it start, or NULL_TREE if that isn't known yet.  NOTED
   tells if the rest is known.  SIZE is the size of the smallest subobject that
   START may point into, or HOST_WIDE_INT_MAX if it isn't constant.  LEAST and
   MOST are the smallest and the largest distance of the pointer from the start
   of the subobject, which are only its real distance if EXACT is set.  A step
   by an offset that isn't constant counts as an index that leads somewhere into
   the subobject, so only the constants from there on are part of the distance,
   and the same goes for a loop.  OUTER is the distance of the subobject from
   the start of the structure or union that it's a member of, or 0 if that isn't
   known.  FLAGS are the steps_flags.  */

struct steps_info
{
  tree start;
  offset_int size;
  offset_int least;
  offset_int most;
  offset_int outer;
  int flags;
  bool exact;
  bool noted;
};

/* The steps_info of each SSA name that object_size_steps_start looked at, kept
   for the function at hand like the object sizes, so a chain of steps is only
   followed once.  */

static hash_map<tree, steps_info> *steps_infos;

/* Return where the steps that lead to PTR start.  That's PTR if there are none
   to follow or NULL_TREE if it isn't known yet.  */

static tree
object_size_known_start (tree ptr)
{
  if (TREE_CODE (ptr) != SSA_NAME || contains_abnormal_ssa_name_p (ptr))
    return ptr;

  return steps_infos->get (ptr)->start;
}

/* Return where the steps that lead to NAME start, going by what's known so far
   about the pointers that NAME comes from.  */

static tree
object_size_find_start (tree name)
{
  tree off, base = object_size_plain_step (name, &off);
  if (base)
    return (contains_abnormal_ssa_name_p (base)
	    ? name : object_size_known_start (base));

  gphi *phi = object_size_plain_phi (name);
  tree start = object_size_known_start (name);
  if (!phi || start == name)
    return name;

  for (unsigned i = 0; i < gimple_phi_num_args (phi); i++)
    {
      tree from = object_size_known_start (gimple_phi_arg_def (phi, i));
      if (!from)
	continue;

      /* The steps only start at a step or a PHI if they can't be followed any
	 further from there.  */
      if (contains_abnormal_ssa_name_p (from)
	  || object_size_plain_step (from, &off)
	  || object_size_plain_phi (from)
	  || (start
	      && !operand_equal_p (start, from, OEP_ADDRESS_OF_SAME_FIELD)))
	return name;

      if (!start)
	start = from;
    }

  return start;
}

/* Return what's known about PTR, given that its steps start from START.  */

static steps_info
object_size_get_steps (tree ptr, tree start)
{
  if (TREE_CODE (ptr) == SSA_NAME && ptr != start)
    return *steps_infos->get (ptr);

  steps_info info = { start, HOST_WIDE_INT_MAX, 0, 0, 0, 0, false, true };
  tree bytes, size, minbytes, minsize, addr = start;
  if (TREE_CODE (start) == SSA_NAME
      && gimple_assign_single_p (SSA_NAME_DEF_STMT (start)))
    addr = gimple_assign_rhs1 (SSA_NAME_DEF_STMT (start));
  if (TREE_CODE (addr) == ADDR_EXPR)
    {
      /* The address of an element doesn't have a static size if the index isn't
	 constant, but its array does.  */
      tree ref = TREE_OPERAND (addr, 0);
      if (TREE_CODE (ref) == ARRAY_REF)
	{
	  tree index = TREE_OPERAND (ref, 1);
	  ref = TREE_OPERAND (ref, 0);
	  if (TREE_CODE (index) != INTEGER_CST)
	    start = build_fold_addr_expr (ref);
	}
      if (TREE_CODE (ref) == COMPONENT_REF)
	{
	  tree pos = byte_position (TREE_OPERAND (ref, 1));
	  if (TREE_CODE (pos) == INTEGER_CST)
	    info.outer = wi::to_offset (pos);
	}
    }

  if (compute_builtin_object_size (start, OST_SUBOBJECT, &bytes, &size)
      && !size_unknown_p (size, OST_SUBOBJECT))
    {
      compute_builtin_object_size (start, OST_SUBOBJECT | OST_MINIMUM,
				   &minbytes, &minsize);
      info.size = wi::to_offset (size_unknown_p (minsize, OST_MINIMUM)
				 ? size : minsize);
      if (tree_int_cst_equal (size, minsize) && tree_int_cst_le (bytes, size))
	{
	  info.least = wi::to_offset (size) - wi::to_offset (bytes);
	  info.most = wi::to_offset (size) - wi::to_offset (minbytes);
	  info.exact = start == info.start && info.least == info.most;
	}
    }
  return info;
}

/* The parts of a pointer offset: the CONSTANT one, if something else is ADDED
   to that and how many things are TAKEN off, as in P -= N + 2, which adds
   -2 - N.  NEGATIVE means that one of the things taken off may be less than
   zero.  The pointer moves forward then, as it does for something added.  */

struct offset_parts
{
  offset_int constant;
  bool added;
  unsigned taken;
  bool negative;
};

/* Return the parts of the offset OFF that gets added to a pointer to get LHS.
   An index computed in the source counts as added, even if it's a difference
   like END - START, which P -= START - END adds as well.  The front end sums up
   the steps in an expression like P - A + B in sizetype, which nothing in the
   source has as its type.  Later passes may use the type of one of the offsets,
   so any sum in such a type counts as several steps if OFF is FOLDED.  A value
   that gets zero-extended is added, too, no matter how it's computed.  Only a
   few definitions are looked at, and the rest counts as added.  */

static offset_parts
object_size_offset_parts (tree lhs, tree off, bool folded)
{
  offset_parts parts = { 0, false, 0, false };

  /* The terms, each with the precision of the narrowest type that it's
     converted to on the way to the offset, or 0 if it gets zero-extended.  */
  auto_vec<std::pair<tree, unsigned>, 16> terms;
  unsigned prec = TYPE_PRECISION (TREE_TYPE (off));

  terms.safe_push (std::make_pair (off, prec));
  for (unsigned i = 0; i < terms.length (); i++)
    {
      off = terms[i].first;
      prec = terms[i].second;
      gassign *def = (TREE_CODE (off) == SSA_NAME && i < 8
		      ? dyn_cast <gassign *> (SSA_NAME_DEF_STMT (off)) : NULL);
      tree_code code = def ? gimple_assign_rhs_code (def) : ERROR_MARK;
      tree op0 = def ? gimple_assign_rhs1 (def) : NULL_TREE;
      tree op1 = def ? gimple_assign_rhs2 (def) : NULL_TREE;
      bool sum = (folded ? ptrofftype_p (TREE_TYPE (off))
		  : TREE_TYPE (off) == sizetype);
      tree taken = NULL_TREE;

      if (TREE_CODE (off) == INTEGER_CST)
	{
	  parts.constant += offset_int::from (wi::to_wide (off), SIGNED);
	  continue;
	}
      else if (CONVERT_EXPR_CODE_P (code))
	{
	  tree type = TREE_TYPE (op0);
	  if (TYPE_UNSIGNED (type) && TYPE_PRECISION (type) < prec)
	    prec = 0;
	  prec = MIN (prec, TYPE_PRECISION (type));
	  terms.safe_push (std::make_pair (op0, prec));
	  continue;
	}
      else if (code == PLUS_EXPR && (sum || TREE_CODE (op1) == INTEGER_CST))
	{
	  terms.safe_push (std::make_pair (op0, prec));
	  terms.safe_push (std::make_pair (op1, prec));
	  continue;
	}
      else if (code == MINUS_EXPR && (sum || TREE_CODE (op0) == INTEGER_CST))
	{
	  terms.safe_push (std::make_pair (op0, prec));
	  if (sum || object_size_negative_constant_p (op0))
	    taken = op1;
	}
      else if (code == NEGATE_EXPR
	       || code == BIT_NOT_EXPR
	       || (code == MULT_EXPR
		   && TREE_CODE (op1) == INTEGER_CST
		   && object_size_negative_constant_p (op1)))
	taken = op0;

      if (!taken || prec == 0)
	parts.added = true;
      else
	{
	  parts.taken++;
	  /* -TAKEN may well be positive in a type that's narrower than int.  */
	  if (prec < TYPE_PRECISION (integer_type_node)
	      || object_size_step_goes_back_p (lhs, taken, false))
	    parts.negative = true;
	}
    }

  return parts;
}

/* INFO is about a pointer.  Change it to be about LHS, which is that pointer
   moved by OFF.  OFF may be several steps FOLDED into one.

   A pointer that may be below the start of the subobject, as after Linux's
   container_of, isn't about the subobject anymore when it moves forward from
   there, even if it lands inside of the subobject or past its end.  Further
   steps back don't matter, since the pointer is only inside then if it was
   inside all along, but P -= N is a step forward if N is negative.  The same
   goes for a pointer past the end that moves back or by an offset that isn't
   constant, for one right at the end that moves on by such an offset, e.g., to
   get at the data behind a header, and for an OFF that goes back and forward by
   itself.  Where else OFF leads doesn't count, since NAME + LEN - 1 is an
   ordinary way to write an index.  */

static void
object_size_add_step (steps_info *info, tree lhs, tree off, bool folded)
{
  if (integer_zerop (off))
    return;

  bool constant = TREE_CODE (off) == INTEGER_CST;
  offset_parts parts = object_size_offset_parts (lhs, off, folded);
  bool back = !parts.added && wi::les_p (parts.constant, 0);
  bool forward = !back || parts.negative;
  int flags = info->flags;
  if (((flags & STEPS_BELOW) && forward)
      || ((flags & STEPS_PAST) && (back || !constant))
      || ((flags & STEPS_END) && !constant && forward)
      || (parts.taken > 1 && parts.negative)
      || (parts.taken
	  && !back
	  && (folded
	      || parts.added
	      || wi::gts_p (parts.constant, info->size))))
    flags |= STEPS_LEFT;
  flags &= back ? STEPS_LEFT | STEPS_BELOW : STEPS_LEFT;

  if (!constant)
    {
      info->least = info->most = 0;
      info->exact = false;
    }
  info->least += parts.constant;
  info->most += parts.constant;

  /* A step back from the subobject goes to the structure around it.  If it's
     not known where the pointer was, a constant that's too small to get to the
     start of the structure is taken to stay in the subobject.  An index such as
     LEN - 1 or 16 - LEN isn't a step back unless it's FOLDED.  */
  if ((parts.taken && back)
      || (info->exact && wi::neg_p (info->least))
      || ((folded || constant)
	  && wi::neg_p (parts.constant)
	  && wi::les_p (info->least, -info->outer)))
    flags |= STEPS_BELOW;

  if (wi::gts_p (info->most, info->size))
    flags |= STEPS_PAST;
  else if (constant && info->most == info->size)
    flags |= STEPS_END;

  info->flags = flags;
}

/* Find out about NAME, going by what's known about the pointers that NAME comes
   from.  Return true if there's something new.  */

static bool
object_size_note_steps (tree name)
{
  tree start = object_size_known_start (name), off;
  if (!start || start == name)
    return false;

  steps_info old = object_size_get_steps (name, start), info = old;
  if (tree base = object_size_plain_step (name, &off))
    {
      info = object_size_get_steps (base, start);
      if (!info.noted)
	return false;
      object_size_add_step (&info, name, off, !object_sizes_early);
    }
  else if (gphi *phi = object_size_plain_phi (name))
    {
      bool loop = false;
      info.noted = false;
      for (unsigned i = 0; i < gimple_phi_num_args (phi); i++)
	{
	  steps_info arg = object_size_get_steps (gimple_phi_arg_def (phi, i),
						  start);
	  if (!arg.noted)
	    loop = true;
	  else if (!info.noted)
	    info = arg;
	  else
	    {
	      info.least = wi::smin (info.least, arg.least);
	      info.most = wi::smax (info.most, arg.most);
	      info.exact &= arg.exact && info.least == info.most;
	      info.flags |= arg.flags;
	    }
	}
      if (!info.noted)
	return false;
      if (loop)
	{
	  info.least = info.most = 0;
	  info.exact = false;
	}
    }

  /* Only the flags can change later on, which takes a loop.  */
  if (old.noted)
    {
      int flags = info.flags | old.flags;
      if (flags == old.flags)
	return false;
      info = old;
      info.flags = flags;
    }
  steps_infos->put (name, info);
  return true;
}

/* Return the pointer that PTR is computed from through a chain of steps, each
   of which moves or copies the result of the one before it.  The chain goes
   through a PHI if everything it merges comes from the same pointer, as in a
   loop that steps a pointer.  Otherwise, it ends at the first pointer that
   isn't the result of a step, such as the address of a member.  Since every
   path to PTR goes through the pointer that gets returned, its value is still
   the one that PTR was computed from.  */

static tree
object_size_steps_start (tree ptr)
{
  auto_vec<tree, 16> names;
  auto_vec<std::pair<tree, unsigned>, 16> stack;
  tree off;
  bool changed;

  /* Collect PTR and the pointers behind it that weren't looked at before, each
     one after the pointers that it comes from.  The distance from the start is
     computed after PTR, which may be past the end of an abnormal name's live
     range, so no chain goes through one of those.  */
  auto visit = [&stack] (tree name)
    {
      if (TREE_CODE (name) == SSA_NAME
	  && !contains_abnormal_ssa_name_p (name)
	  && !steps_infos->get (name))
	{
	  steps_infos->put (name, {});
	  stack.safe_push (std::make_pair (name, 0));
	}
    };

  visit (ptr);
  while (!stack.is_empty ())
    {
      tree name = stack.last ().first;
      unsigned i = stack.last ().second++;
      tree base = object_size_plain_step (name, &off);
      gphi *phi = base ? NULL : object_size_plain_phi (name);
      if (base && i == 0)
	visit (base);
      else if (phi && i < gimple_phi_num_args (phi))
	visit (gimple_phi_arg_def (phi, i));
      else
	{
	  names.safe_push (name);
	  stack.pop ();
	}
    }

  /* Then find out where all of them start.  A loop takes more than one round,
     since it leads back to a pointer that isn't known in the first one.  The
     distances have to wait until the starts are final.  */
  do
    {
      changed = false;
      for (tree name : names)
	{
	  tree start = object_size_find_start (name);
	  if (start != object_size_known_start (name))
	    {
	      steps_infos->get (name)->start = start;
	      changed = true;
	    }
	}
    }
  while (changed);

  do
    {
      changed = false;
      for (tree name : names)
	changed |= object_size_note_steps (name);
    }
  while (changed);

  /* Unreachable code can have a chain that only leads back to itself.  */
  tree start = object_size_known_start (ptr);
  return start ? start : ptr;
}

/* Return how far PTR is from START, the pointer that object_size_steps_start
   returned for it.  A few steps in a row are summed up, since their offsets
   tell later passes more than the two pointers do.  */

static tree
object_size_steps_offset (tree ptr, tree start)
{
  tree off = size_zero_node;
  tree p = ptr, base, step;
  int limit = 8;
  while (p != start
	 && (base = object_size_plain_step (p, &step))
	 && !contains_abnormal_ssa_name_p (step)
	 && (integer_zerop (step) || limit-- > 0))
    {
      off = fold_build2 (PLUS_EXPR, sizetype, step, off);
      p = base;
    }

  return (p == start
	  ? off
	  : fold_build2 (MINUS_EXPR, sizetype, fold_convert (sizetype, ptr),
			 fold_convert (sizetype, unshare_expr (start))));
}

/* Return true if PTR comes from a subobject of a known size through several
   steps and has left that subobject before the last one, or may have.  */

static bool
object_size_left_subobject_p (tree ptr)
{
  steps_info info = object_size_get_steps (ptr, object_size_steps_start (ptr));
  return info.size != HOST_WIDE_INT_MAX && (info.flags & STEPS_LEFT);
}

/* Compute object_sizes for VAR, defined to the result of an assignment
   with operator POINTER_PLUS_EXPR, or of a PHI that merges pointers stepped
   from the same start.  Return true if the object size might need
   reexamination later.  */

static bool
plus_stmt_object_size (struct object_size_info *osi, tree var, gimple *stmt)
{
  int object_size_type = osi->object_size_type;
  unsigned int varno = SSA_NAME_VERSION (var);
  tree bytes, wholesize, encoded = NULL_TREE;
  tree op0, op1;
  bool reexamine = false;
  bool in_loop = false;
  bool left = false;

  op0 = object_size_step_base (stmt, &op1);
  if (op0)
    ;
  else if (gimple_code (stmt) == GIMPLE_PHI
	   || gimple_assign_rhs_code (stmt) == COND_EXPR)
    op0 = var;
  else if (gimple_assign_rhs_code (stmt) == ADDR_EXPR)
    {
      tree rhs = TREE_OPERAND (gimple_assign_rhs1 (stmt), 0);
      gcc_assert (TREE_CODE (rhs) == MEM_REF);
      op0 = TREE_OPERAND (rhs, 0);
      op1 = TREE_OPERAND (rhs, 1);
    }
  else
    gcc_unreachable ();

  if (object_sizes_unknown_p (object_size_type, varno))
    return false;

  /* The dynamic size of a subobject after a chain of steps only depends on
     where the last step lands, which is a single offset from where the chain
     starts.  Taken one at a time, a step that leaves the subobject downward
     keeps the pointer outside of it for good, even when a later step brings it
     back inside or past the end, since the size of a pointer below the
     subobject can't carry how far below it went.  A loop would also have to
     carry the sizes from one iteration to the next.  Take the whole chain as
     one step instead, which gives 0 at or past the end of the subobject, the
     exact size inside of it and the bound of the enclosing object below it.
     Only a pointer that's known to have left the subobject before the last step
     gets the bound of the enclosing object wherever it lands.  */
  if (object_size_encodes_p (object_size_type))
    {
      tree start = object_size_steps_start (op0);
      steps_info info = object_size_get_steps (op0, start);
      object_size_add_step (&info, var, op1,
			    object_size_offset_folded_p (stmt));
      left = info.flags & STEPS_LEFT;
      if (start != op0)
	{
	  op1 = fold_build2 (PLUS_EXPR, sizetype,
			     object_size_steps_offset (op0, start),
			     fold_convert (sizetype, op1));
	  op0 = start;
	}

      /* A step that isn't folded doesn't tell how far past the end of the
	 subobject it lands, which a folded one after it needs to know.  Any
	 such step that's still behind OP0 isn't part of the sum, e.g., since
	 the steps start from several pointers.  */
      if (object_sizes_early
	  && object_size_offset_folded_p (stmt)
	  && object_size_unfolded_step_p (op0))
	{
	  unknown_object_size (osi, var);
	  return false;
	}
    }

  /* Handle PTR + OFFSET here.  */
  if ((TREE_CODE (op0) == SSA_NAME || TREE_CODE (op0) == ADDR_EXPR))
    {
      if (TREE_CODE (op0) == SSA_NAME)
	{
	  if (osi->pass == 0)
	    {
	      /* If VAR is in a dependency loop through OP0, then OP0 was
		 already visited or walking it gets back to VAR and marks it for
		 reexamination.  OP0 was also visited already when another
		 pointer computed from it got walked first, e.g., an earlier
		 argument of the same PHI, so it only counts when the chain
		 behind OP0 leads back to VAR.  A loop entered elsewhere can
		 get past this, which can only make the maximum larger.  */
	      in_loop = (bitmap_bit_p (osi->visited, SSA_NAME_VERSION (op0))
			 && object_size_step_repeats_p (var, op0));
	      collect_object_sizes_for (osi, op0);
	      in_loop |= bitmap_bit_p (osi->reexamine, varno);
	    }
	  else
	    in_loop = object_size_step_repeats_p (var, op0);

	  bytes = object_sizes_get (osi, SSA_NAME_VERSION (op0));
	  wholesize = object_sizes_get (osi, SSA_NAME_VERSION (op0), true);
	  encoded = object_sizes_get_encoded (osi, SSA_NAME_VERSION (op0));
	  reexamine = bitmap_bit_p (osi->reexamine, SSA_NAME_VERSION (op0));
	}
      else
	{
	  /* op0 will be ADDR_EXPR here.  We should never come here during
	     reexamination.  */
	  gcc_checking_assert (osi->pass == 0);
	  addr_object_size (osi, op0, object_size_type, &bytes, &wholesize,
			    &encoded);
	}

      bool pos_offset = (size_valid_p (op1, 0)
			 && compare_tree_int (op1, offset_limit) <= 0);

      bool maxsub = ((object_size_type & (OST_SUBOBJECT | OST_MINIMUM))
		     == OST_SUBOBJECT);
      bool folded = maxsub && object_size_offset_folded_p (stmt);

      /* The static maximum for a pointer stepped back in a loop or moved by a
	 non-constant offset presumes the pointer never went below where it
	 started.  A step that may take it below the subobject, or a constant
	 going forward from a pointer that may already be there, gives a
	 pointer that can have more left than the maximum says.  Saying too
	 little aborts on valid code, so the subobject can't be trusted and
	 only the whole object bounds such a pointer.  */
      bool back = (maxsub
		   && !(object_size_type & OST_DYNAMIC)
		   && object_size_step_returns_p (var, op0, op1));

      /* Folding can merge the way from one member to another with an index into
	 the new member, as in container_of (h, struct msg, hdr)->body + n in an
	 inlined function.  The static maximum presumes that the index isn't
	 negative, so the constant part of the offset alone tells whether the
	 pointer left the old member, and what's left from there is still a
	 maximum.  A constant that lands inside the old member looks the same as
	 one from the source though, so what's left of the old member counts
	 then, even if the pointer really is in the new one.  */
      tree coff = op1, was = bytes;
      if (folded
	  && !(object_size_type & OST_DYNAMIC)
	  && TREE_CODE (op1) != INTEGER_CST)
	{
	  tree voff, cst;
	  split_constant_offset (op1, &voff, &cst);
	  if (tree_int_cst_sgn (cst) > 0)
	    coff = fold_convert (sizetype, cst);
	}

      /* What's left is a chain of exact constants, whose maximum already
	 tracks the lowest pointer.  Going past the end of that maximum after a
	 step back isn't necessarily past the end of the subobject, so handle
	 it like a folded offset.  */
      bool below = false;
      if (maxsub
	  && !folded
	  && pos_offset
	  && TREE_CODE (op0) == SSA_NAME
	  && TREE_CODE (op1) == INTEGER_CST
	  && !size_unknown_p (bytes, 0)
	  && TREE_CODE (bytes) == INTEGER_CST
	  && TREE_CODE (wholesize) == INTEGER_CST)
	{
	  tree top = size_binop (MAX_EXPR, wholesize, bytes);
	  tree net = size_binop (MINUS_EXPR,
				 size_binop (PLUS_EXPR, top,
					     fold_convert (sizetype, op1)),
				 bytes);
	  below = (tree_int_cst_le (top, net)
		   && object_size_variable_offset_p (op0, true));
	}
      folded |= below;

      /* A static non-constant offset is presumed to stay in the subobject,
	 as described below, so it doesn't go below the start of an object
	 reached through a parameter either.  The bias for that could only
	 turn its size into an unknown one in size_for_offset.  */
      tree offwhole = wholesize;
      if (!pos_offset
	  && !size_unknown_p (bytes, 0)
	  && !(maxsub
	       && !(object_size_type & OST_DYNAMIC)
	       && TREE_CODE (op1) != INTEGER_CST))
	offwhole = wholesize_for_offset (op0, op1, wholesize,
					 object_size_type);

      /* size_for_offset doesn't make sense for -1 size, but it does for size 0
	 since the wholesize could be non-zero and a negative offset could give
	 a non-zero size.  */
      if (size_unknown_p (bytes, 0))
	;
      /* The size of the whole object doesn't depend on the fixed point for the
	 subobject, so this gives the same answer on a loop in every pass.  */
      else if (back)
	{
	  tree sz, whole;
	  compute_builtin_object_size (var, object_size_type & ~OST_SUBOBJECT,
				       &sz, &whole);
	  bytes = sz;
	  wholesize = size_unknown_p (whole, object_size_type) ? sz : whole;
	}
      /* A static non-constant offset that isn't negated is presumed to stay in
	 the subobject unless its constant part leaves it, since a static
	 maximum subobject size would be of no use for such pointers otherwise.
	 The same goes for a step that repeats in a loop, since its sizes only
	 settle at the fixed point.  Anything else may leave the subobject
	 downward, or in either direction when the offset may be folded.  That
	 includes a constant offset from a pointer that a loop has stepped or
	 selected, which has to be looked at in every pass since the pointer's
	 sizes may only be complete in a later one.  */
      else if (maxsub
	       && (!pos_offset || folded || left
		   || (encoded && !integer_zerop (encoded)))
	       && ((object_size_type & OST_DYNAMIC)
		   || (TREE_CODE (coff) == INTEGER_CST && !in_loop))
	       && size_outside_subobject (object_size_type, op0, coff, folded,
					  left, &bytes, &wholesize, &encoded))
	{
	  /* An index that goes back from the constant part may stay in the old
	     member, or have more left of the enclosing object if its range
	     tells that it can be negative.  */
	  if (coff != op1)
	    {
	      bytes = size_binop (MAX_EXPR, bytes, was);
	      wholesize = size_binop (MAX_EXPR, wholesize, bytes);
	      if (object_size_offset_steps_back_p (op1, false))
		bytes = wholesize;
	    }
	}
      /* The same offset on a pointer in a loop, where the size of the subobject
	 is the best the fixed point can do.  */
      else if (below && (in_loop || osi->pass > 0))
	bytes = wholesize;
      /* No whole size works for a pointer that may come from both a parameter
	 and something else, since a step back may leave the parameter's object
	 with more bytes than any whole size that's right for the rest.  The
	 same goes for a .ACCESS_WITH_SIZE result in place of the parameter.  */
      else if (!offwhole)
	bytes = size_unknown (object_size_type);
      /* In the static case, We want SIZE_FOR_OFFSET to go a bit easy on us if
	 it sees a negative offset since BYTES could have been
	 overestimated.  */
      else if ((object_size_type & OST_DYNAMIC)
	       || bytes != offwhole
	       || pos_offset)
	bytes = size_for_offset (bytes, op1, offwhole,
				 ((object_size_type & OST_DYNAMIC)
				  || pos_offset));
      /* In the static case, with a negative offset, the best estimate for
	 minimum size is size_unknown but for maximum size, the wholesize is a
	 better estimate than size_unknown.  */
      else if (object_size_type & OST_MINIMUM)
	bytes = size_unknown (object_size_type);
      else
	bytes = wholesize;

      /* If the size ends up being unknown (either intentionally or because
	 SIZE_FOR_OFFSET returned a zero size, which happens to be the unknown
	 value for OST_MINIMUM), reset wholesize too.  */
      if (size_unknown_p (bytes, object_size_type))
	{
	  wholesize = size_unknown (object_size_type);
	  reexamine = false;
	}
    }
  else
    bytes = wholesize = size_unknown (object_size_type);

  if (!size_valid_p (bytes, object_size_type)
      || !size_valid_p (wholesize, object_size_type))
    bytes = wholesize = size_unknown (object_size_type);

  if (object_sizes_set (osi, varno, bytes, wholesize, encoded))
    osi->changed = true;
  return reexamine;
}

/* Compute the dynamic object size for VAR.  Return the result in SIZE and
   WHOLESIZE, and the flag that tells whether SIZE may be an encoding in
   ENCODED.  */

static bool
dynamic_object_size (struct object_size_info *osi, tree var,
		     tree *size, tree *wholesize, tree *encoded)
{
  int object_size_type = osi->object_size_type;
  bool reexamine = false;

  *encoded = NULL_TREE;
  if (TREE_CODE (var) == SSA_NAME)
    {
      unsigned varno = SSA_NAME_VERSION (var);

      collect_object_sizes_for (osi, var);
      *size = object_sizes_get (osi, varno);
      *wholesize = object_sizes_get (osi, varno, true);
      *encoded = object_sizes_get_encoded (osi, varno);
      reexamine = bitmap_bit_p (osi->reexamine, varno);
    }
  else if (TREE_CODE (var) == ADDR_EXPR)
    addr_object_size (osi, var, object_size_type, size, wholesize, encoded);
  else
    *size = *wholesize = size_unknown (object_size_type);

  return reexamine;
}

/* Compute object_sizes for VAR, defined at STMT, which is
   a COND_EXPR.  Return true if the object size might need reexamination
   later.  */

static bool
cond_expr_object_size (struct object_size_info *osi, tree var, gimple *stmt)
{
  tree then_, else_;
  int object_size_type = osi->object_size_type;
  unsigned int varno = SSA_NAME_VERSION (var);
  bool reexamine = false;

  gcc_assert (gimple_assign_rhs_code (stmt) == COND_EXPR);

  if (object_sizes_unknown_p (object_size_type, varno))
    return false;

  then_ = gimple_assign_rhs2 (stmt);
  else_ = gimple_assign_rhs3 (stmt);

  if (object_size_type & OST_DYNAMIC)
    {
      tree then_size, then_wholesize, else_size, else_wholesize;
      tree then_enc, else_enc = NULL_TREE;

      reexamine |= dynamic_object_size (osi, then_, &then_size,
					&then_wholesize, &then_enc);
      if (!size_unknown_p (then_size, object_size_type))
	reexamine |= dynamic_object_size (osi, else_, &else_size,
					  &else_wholesize, &else_enc);

      tree cond_size, cond_wholesize, cond_enc = NULL_TREE;
      if (size_unknown_p (then_size, object_size_type)
	  || size_unknown_p (else_size, object_size_type))
	cond_size = cond_wholesize = size_unknown (object_size_type);
      else
	{
	  cond_size = fold_build3 (COND_EXPR, sizetype,
				   gimple_assign_rhs1 (stmt),
				   then_size, else_size);
	  cond_wholesize = fold_build3 (COND_EXPR, sizetype,
					gimple_assign_rhs1 (stmt),
					then_wholesize, else_wholesize);
	  if (then_enc || else_enc)
	    cond_enc = fold_build3 (COND_EXPR, sizetype,
				    gimple_assign_rhs1 (stmt),
				    then_enc ? then_enc : size_zero_node,
				    else_enc ? else_enc : size_zero_node);
	}

      object_sizes_set (osi, varno, cond_size, cond_wholesize, cond_enc);

      return reexamine;
    }

  if (TREE_CODE (then_) == SSA_NAME)
    reexamine |= merge_object_sizes (osi, var, then_);
  else
    expr_object_size (osi, var, then_);

  if (object_sizes_unknown_p (object_size_type, varno))
    return reexamine;

  if (TREE_CODE (else_) == SSA_NAME)
    reexamine |= merge_object_sizes (osi, var, else_);
  else
    expr_object_size (osi, var, else_);

  return reexamine;
}

/* Find size of an object passed as a parameter to the function.  */

static void
parm_object_size (struct object_size_info *osi, tree var)
{
  int object_size_type = osi->object_size_type;
  tree parm = SSA_NAME_VAR (var);

  if (!(object_size_type & OST_DYNAMIC) || !POINTER_TYPE_P (TREE_TYPE (parm)))
    {
      expr_object_size (osi, var, parm);
      return;
    }

  /* Look for access attribute.  */
  rdwr_map rdwr_idx;

  tree fndecl = cfun->decl;
  const attr_access *access = get_parm_access (rdwr_idx, parm, fndecl);
  tree typesize = TYPE_SIZE_UNIT (TREE_TYPE (TREE_TYPE (parm)));
  tree sz = NULL_TREE;

  /* If we have an access attribute with a usable size argument... */
  if (access && access->sizarg != UINT_MAX
      /* ... and either PARM is void * or has a type that is complete and has a
	 constant size... */
      && ((typesize && poly_int_tree_p (typesize))
	  || (!typesize && VOID_TYPE_P (TREE_TYPE (TREE_TYPE (parm))))))
    {
      tree fnargs = DECL_ARGUMENTS (fndecl);
      tree arg = NULL_TREE;
      unsigned argpos = 0;

      /* ... then walk through the parameters to pick the size parameter and
	 safely scale it by the type size if needed.

	 TODO: we could also compute the size of VLAs where the size is
	 given by a function parameter.  */
      for (arg = fnargs; arg; arg = TREE_CHAIN (arg), ++argpos)
	if (argpos == access->sizarg)
	  {
	    gcc_assert (INTEGRAL_TYPE_P (TREE_TYPE (arg)));
	    sz = get_or_create_ssa_default_def (cfun, arg);
	    if (sz != NULL_TREE)
	      {
		sz = fold_convert (sizetype, sz);
		if (typesize)
		  sz = size_binop (MULT_EXPR, sz, typesize);
	      }
	    break;
	  }
    }
  if (!sz)
    sz = size_unknown (object_size_type);

  object_sizes_set (osi, SSA_NAME_VERSION (var), sz, sz);
}

/* Compute an object size expression for VAR, which is the result of a PHI
   node.  */

static void
phi_dynamic_object_size (struct object_size_info *osi, tree var)
{
  int object_size_type = osi->object_size_type;
  unsigned int varno = SSA_NAME_VERSION (var);
  gimple *stmt = SSA_NAME_DEF_STMT (var);
  unsigned i, num_args = gimple_phi_num_args (stmt);
  bool wholesize_needed = false;

  /* The extra space is for the PHI result at the end, which object_sizes_set
     sets for us.  */
  tree sizes = make_tree_vec (num_args + 1);
  tree wholesizes = make_tree_vec (num_args + 1);
  tree encodeds = make_tree_vec (num_args + 1);
  bool encoded_needed = false;

  /* Bail out if the size of any of the PHI arguments cannot be
     determined.  */
  for (i = 0; i < num_args; i++)
    {
      edge e = gimple_phi_arg_edge (as_a <gphi *> (stmt), i);
      if (e->flags & EDGE_COMPLEX)
	break;

      tree rhs = gimple_phi_arg_def (stmt, i);
      tree size, wholesize, encoded;

      dynamic_object_size (osi, rhs, &size, &wholesize, &encoded);

      if (size_unknown_p (size, object_size_type))
       break;

      if (size != wholesize)
	wholesize_needed = true;
      if (!encoded)
	encoded = size_zero_node;
      else if (!integer_zerop (encoded))
	encoded_needed = true;

      TREE_VEC_ELT (sizes, i) = size;
      TREE_VEC_ELT (wholesizes, i) = wholesize;
      TREE_VEC_ELT (encodeds, i) = encoded;
    }

  /* A dependency loop through this PHI has handed out a placeholder for the
     flag while looking at the arguments, which then needs a PHI to define it
     even if the flag is zero for all of them.  */
  if (object_sizes[object_size_type][varno].encoded)
    encoded_needed = true;

  if (i < num_args || !encoded_needed)
    {
      ggc_free (encodeds);
      encodeds = NULL_TREE;
    }

  if (i < num_args)
    {
      ggc_free (sizes);
      ggc_free (wholesizes);
      sizes = wholesizes = size_unknown (object_size_type);
    }

  /* Point to the same TREE_VEC so that we can avoid emitting two PHI
     nodes.  A dependency loop through this PHI has already handed out separate
     placeholders for its size and whole size though, which then both need a
     PHI to define them.  */
  else if (!wholesize_needed && !bitmap_bit_p (osi->reexamine, varno))
    {
      ggc_free (wholesizes);
      wholesizes = sizes;
    }

  object_sizes_set (osi, varno, sizes, wholesizes, encodeds);
}

/* Compute object sizes for VAR.
   For ADDR_EXPR an object size is the number of remaining bytes
   to the end of the object (where what is considered an object depends on
   OSI->object_size_type).
   For allocation GIMPLE_CALL like malloc or calloc object size is the size
   of the allocation.
   For POINTER_PLUS_EXPR where second operand is a constant integer,
   object size is object size of the first operand minus the constant.
   If the constant is bigger than the number of remaining bytes until the
   end of the object, object size is 0, but if it is instead a pointer
   subtraction, object size is size_unknown (object_size_type).
   To differentiate addition from subtraction, ADDR_EXPR returns
   size_unknown (object_size_type) for all objects bigger than half of the
   address space, and constants less than half of the address space are
   considered addition, while bigger constants subtraction.
   For a memcpy like GIMPLE_CALL that always returns one of its arguments, the
   object size is object size of that argument.
   Otherwise, object size is the maximum of object sizes of variables
   that it might be set to.  */

static void
collect_object_sizes_for (struct object_size_info *osi, tree var)
{
  int object_size_type = osi->object_size_type;
  unsigned int varno = SSA_NAME_VERSION (var);
  gimple *stmt;
  bool reexamine;

  if (bitmap_bit_p (computed[object_size_type], varno))
    return;

  if (osi->pass == 0)
    {
      if (bitmap_set_bit (osi->visited, varno))
	{
	  /* Initialize to 0 for maximum size and M1U for minimum size so that
	     it gets immediately overridden.  */
	  object_sizes_initialize (osi, varno,
				   size_initval (object_size_type),
				   size_initval (object_size_type));
	}
      else
	{
	  /* Found a dependency loop.  Mark the variable for later
	     re-examination.  */
	  if (object_size_type & OST_DYNAMIC)
	    object_sizes_set_temp (osi, varno);

	  bitmap_set_bit (osi->reexamine, varno);
	  if (dump_file && (dump_flags & TDF_DETAILS))
	    {
	      fprintf (dump_file, "Found a dependency loop at ");
	      print_generic_expr (dump_file, var, dump_flags);
	      fprintf (dump_file, "\n");
	    }
	  return;
	}
    }

  if (dump_file && (dump_flags & TDF_DETAILS))
    {
      fprintf (dump_file, "Visiting use-def links for ");
      print_generic_expr (dump_file, var, dump_flags);
      fprintf (dump_file, "\n");
    }

  stmt = SSA_NAME_DEF_STMT (var);
  reexamine = false;

  /* Look up the indexes of an address that STMT computes at STMT.  The range
     an index has there holds wherever VAR is used, and so does the size that
     gets recorded for VAR.  */
  gimple *outer_stmt = object_size_stmt;
  if (outer_stmt)
    object_size_stmt = gimple_bb (stmt) ? stmt : NULL;

  /* An inlined function can fold the address of a member to the pointer that it
     was given, which leaves nothing but a copy or a merge of that pointer.  A
     step in the function's own body before it doesn't tell what's left of the
     new member, so handle the copy like a folded step that doesn't move the
     pointer.  */
  bool refolded = (object_sizes_early
		   && object_size_encodes_p (object_size_type)
		   && object_size_offset_folded_p (stmt)
		   && object_size_unfolded_step_p (var));

  switch (gimple_code (stmt))
    {
    case GIMPLE_ASSIGN:
      {
	tree rhs = gimple_assign_rhs1 (stmt);
        if (refolded
	    || gimple_assign_rhs_code (stmt) == POINTER_PLUS_EXPR
	    || (gimple_assign_rhs_code (stmt) == ADDR_EXPR
		&& TREE_CODE (TREE_OPERAND (rhs, 0)) == MEM_REF))
          reexamine = plus_stmt_object_size (osi, var, stmt);
	else if (gimple_assign_rhs_code (stmt) == COND_EXPR)
	  reexamine = cond_expr_object_size (osi, var, stmt);
        else if (gimple_assign_single_p (stmt)
                 || gimple_assign_unary_nop_p (stmt))
          {
            if (TREE_CODE (rhs) == SSA_NAME
                && POINTER_TYPE_P (TREE_TYPE (rhs)))
	      reexamine = merge_object_sizes (osi, var, rhs);
            else
              expr_object_size (osi, var, rhs);
          }
        else
	  unknown_object_size (osi, var);
        break;
      }

    case GIMPLE_CALL:
      {
	gcall *call_stmt = as_a <gcall *> (stmt);
        tree arg = pass_through_call (call_stmt);
	if (refolded)
	  reexamine = plus_stmt_object_size (osi, var, stmt);
	else if (arg)
          {
            if (TREE_CODE (arg) == SSA_NAME
                && POINTER_TYPE_P (TREE_TYPE (arg)))
	      reexamine = merge_object_sizes (osi, var, arg);
            else
              expr_object_size (osi, var, arg);
          }
        else
	  reexamine = call_object_size (osi, var, call_stmt);
	break;
      }

    case GIMPLE_ASM:
      /* Pointers defined by __asm__ statements can point anywhere.  */
      unknown_object_size (osi, var);
      break;

    case GIMPLE_NOP:
      if (SSA_NAME_VAR (var)
	  && TREE_CODE (SSA_NAME_VAR (var)) == PARM_DECL)
	parm_object_size (osi, var);
      else
	/* Uninitialized SSA names point nowhere.  */
	unknown_object_size (osi, var);
      break;

    case GIMPLE_PHI:
      {
	unsigned i;

	if (refolded
	    || (object_size_encodes_p (object_size_type)
		&& object_size_steps_start (var) != var))
	  {
	    reexamine = plus_stmt_object_size (osi, var, stmt);
	    break;
	  }

	if (object_size_type & OST_DYNAMIC)
	  {
	    phi_dynamic_object_size (osi, var);
	    break;
	  }

	for (i = 0; i < gimple_phi_num_args (stmt); i++)
	  {
	    tree rhs = gimple_phi_arg (stmt, i)->def;

	    if (object_sizes_unknown_p (object_size_type, varno))
	      break;

	    if (TREE_CODE (rhs) == SSA_NAME)
	      reexamine |= merge_object_sizes (osi, var, rhs);
	    else if (osi->pass == 0)
	      expr_object_size (osi, var, rhs);
	  }
	break;
      }

    default:
      gcc_unreachable ();
    }

  object_size_stmt = outer_stmt;

  /* Dynamic sizes use placeholder temps to return an answer, so it is always
     safe to set COMPUTED for them.  */
  if ((object_size_type & OST_DYNAMIC)
      || !reexamine || object_sizes_unknown_p (object_size_type, varno))
    {
      bitmap_set_bit (computed[object_size_type], varno);
      if (!(object_size_type & OST_DYNAMIC))
	bitmap_clear_bit (osi->reexamine, varno);
      /* The REEXAMINE flag for dynamic size expressions needs to propagate so
	 that there are no stale references to SSA names released during
	 unknown size propagation in gimplify_size_expressions.  */
      else if (reexamine)
	{
	  gcc_checking_assert (!object_sizes_unknown_p (object_size_type,
							varno));
	  bitmap_set_bit (osi->reexamine, varno);
	}
    }
  else
    {
      bitmap_set_bit (osi->reexamine, varno);
      if (dump_file && (dump_flags & TDF_DETAILS))
	{
	  fprintf (dump_file, "Need to reexamine ");
	  print_generic_expr (dump_file, var, dump_flags);
	  fprintf (dump_file, "\n");
	}
    }
}


/* Helper function for check_for_plus_in_loops.  Called recursively
   to detect loops.  */

static void
check_for_plus_in_loops_1 (struct object_size_info *osi, tree var,
			   unsigned int depth)
{
  gimple *stmt = SSA_NAME_DEF_STMT (var);
  unsigned int varno = SSA_NAME_VERSION (var);

  if (osi->depths[varno])
    {
      if (osi->depths[varno] != depth)
	{
	  unsigned int *sp;

	  /* Found a loop involving pointer addition.  */
	  for (sp = osi->tos; sp > osi->stack; )
	    {
	      --sp;
	      bitmap_clear_bit (osi->reexamine, *sp);
	      bitmap_set_bit (computed[osi->object_size_type], *sp);
	      object_sizes_set (osi, *sp, size_zero_node,
				object_sizes_get (osi, *sp, true));
	      if (*sp == varno)
		break;
	    }
	}
      return;
    }
  else if (! bitmap_bit_p (osi->reexamine, varno))
    return;

  osi->depths[varno] = depth;
  *osi->tos++ = varno;

  switch (gimple_code (stmt))
    {

    case GIMPLE_ASSIGN:
      {
        if ((gimple_assign_single_p (stmt)
             || gimple_assign_unary_nop_p (stmt))
            && TREE_CODE (gimple_assign_rhs1 (stmt)) == SSA_NAME)
          {
            tree rhs = gimple_assign_rhs1 (stmt);

            check_for_plus_in_loops_1 (osi, rhs, depth);
          }
        else if (gimple_assign_rhs_code (stmt) == POINTER_PLUS_EXPR)
          {
            tree basevar = gimple_assign_rhs1 (stmt);
            tree cst = gimple_assign_rhs2 (stmt);

            gcc_assert (TREE_CODE (cst) == INTEGER_CST);

            check_for_plus_in_loops_1 (osi, basevar,
                                       depth + !integer_zerop (cst));
          }
        else
          gcc_unreachable ();
        break;
      }

    case GIMPLE_CALL:
      {
	gcall *call_stmt = as_a <gcall *> (stmt);
        tree arg = pass_through_call (call_stmt);
        if (arg)
          {
            if (TREE_CODE (arg) == SSA_NAME)
              check_for_plus_in_loops_1 (osi, arg, depth);
            else
              gcc_unreachable ();
          }
        break;
      }

    case GIMPLE_PHI:
      {
	unsigned i;

	for (i = 0; i < gimple_phi_num_args (stmt); i++)
	  {
	    tree rhs = gimple_phi_arg (stmt, i)->def;

	    if (TREE_CODE (rhs) == SSA_NAME)
	      check_for_plus_in_loops_1 (osi, rhs, depth);
	  }
	break;
      }

    default:
      gcc_unreachable ();
    }

  osi->depths[varno] = 0;
  osi->tos--;
}


/* Check if some pointer we are computing object size of is being increased
   within a loop.  If yes, assume all the SSA variables participating in
   that loop have minimum object sizes 0.  */

static void
check_for_plus_in_loops (struct object_size_info *osi, tree var)
{
  auto *stmt = dyn_cast<gassign *> (SSA_NAME_DEF_STMT (var));

  /* NOTE: In the pre-tuples code, we handled a CALL_EXPR here,
     and looked for a POINTER_PLUS_EXPR in the pass-through
     argument, if any.  In GIMPLE, however, such an expression
     is not a valid call operand.  */

  if (stmt && gimple_assign_rhs_code (stmt) == POINTER_PLUS_EXPR)
    {
      tree basevar = gimple_assign_rhs1 (stmt);
      tree offset = gimple_assign_rhs2 (stmt);

      /* Skip non-positive offsets.  */
      if (TREE_CODE (offset) != INTEGER_CST
	  || integer_zerop (offset) || compare_tree_int (offset, offset_limit) > 0)
        return;

      osi->depths[SSA_NAME_VERSION (basevar)] = 1;
      *osi->tos++ = SSA_NAME_VERSION (basevar);
      check_for_plus_in_loops_1 (osi, var, 2);
      osi->depths[SSA_NAME_VERSION (basevar)] = 0;
      osi->tos--;
    }
}


/* The questions about the chain of definitions of a pointer whose answers are
   kept for the function at hand.  Each of them walks the whole chain behind
   the pointer, and the pass asks them again about the same pointer for each
   step built on it and for each call that uses it.  */

enum object_size_chain_query
{
  CHAIN_MAY_STEP_BACK,
  CHAIN_REPEATS,
  CHAIN_STEPS_BACK,
  CHAIN_UNION_MEMBER,
  CHAIN_END
};

/* For each of those questions, by the SSA name version of a pointer: which
   pointers have an answer, and which of those answered true.  */

static bitmap chain_known[CHAIN_END];
static bitmap chain_answer[CHAIN_END];

/* Return the answer FN gives to QUERY for PTR, which is only worked out the
   first time the pass asks about an SSA name and is kept until the pass is
   done with the function, like the object sizes themselves.  FN walks the
   chain with a visited set and a limit of its own, so its answer doesn't
   depend on who asked: a chain cut short by the limit gives the conservative
   true, and false only comes from a complete walk.  */

static bool
object_size_chain_memo (enum object_size_chain_query query, tree ptr,
			bool (*fn) (tree))
{
  if (TREE_CODE (ptr) != SSA_NAME)
    return fn (ptr);

  unsigned int version = SSA_NAME_VERSION (ptr);
  if (bitmap_bit_p (chain_known[query], version))
    return bitmap_bit_p (chain_answer[query], version);

  bool answer = fn (ptr);
  bitmap_set_bit (chain_known[query], version);
  if (answer)
    bitmap_set_bit (chain_answer[query], version);

  return answer;
}

/* Initialize data structures for the object size computation.  */

void
init_object_sizes (void)
{
  int object_size_type;

  if (computed[0])
    return;

  for (object_size_type = 0; object_size_type < OST_END; object_size_type++)
    {
      object_sizes_grow (object_size_type);
      computed[object_size_type] = BITMAP_ALLOC (NULL);
    }

  open_starts = BITMAP_ALLOC (NULL);
  closed_starts = BITMAP_ALLOC (NULL);
  looping_starts = BITMAP_ALLOC (NULL);

  step_repeats_known = BITMAP_ALLOC (NULL);
  step_repeats = BITMAP_ALLOC (NULL);

  init_offset_limit ();

  for (int i = 0; i < CHAIN_END; i++)
    {
      chain_known[i] = BITMAP_ALLOC (NULL);
      chain_answer[i] = BITMAP_ALLOC (NULL);
    }

  steps_infos = new hash_map<tree, steps_info>;
}


/* Destroy data structures after the object size computation.  */

void
fini_object_sizes (void)
{
  int object_size_type;

  for (int i = 0; i < CHAIN_END; i++)
    {
      BITMAP_FREE (chain_known[i]);
      BITMAP_FREE (chain_answer[i]);
    }

  delete steps_infos;
  steps_infos = NULL;

  for (object_size_type = 0; object_size_type < OST_END; object_size_type++)
    {
      object_sizes_release (object_size_type);
      BITMAP_FREE (computed[object_size_type]);
    }

  BITMAP_FREE (open_starts);
  BITMAP_FREE (closed_starts);
  BITMAP_FREE (looping_starts);

  BITMAP_FREE (step_repeats_known);
  BITMAP_FREE (step_repeats);
}

/* Dummy valueize function.  */

static tree
do_valueize (tree t)
{
  return t;
}

/* Walk the chain of definitions of PTR and call STEP with the result, the base
   and the offset of each step that moves a pointer.  Return true as soon as
   STEP does.  A negative value from STEP leaves out what's behind that step.  A
   chain too long to walk also gives true, which is the conservative answer for
   all the users of this.  With SUBOBJECT, stop at the address of a member:
   where the enclosing object came from says nothing about where a pointer is
   relative to one of that object's members.  If MEMBER isn't null, also return
   true as soon as it does for what one of the addresses refers to.  */

template <typename F>
static bool
object_size_walk_steps (tree ptr, F step, bool subobject = false,
			bool (*member) (tree) = NULL)
{
  auto_bitmap visited;
  auto_vec<tree, 8> worklist;
  int limit = param_ssa_name_def_chain_limit;
  int res;

  worklist.safe_push (ptr);
  while (!worklist.is_empty ())
    {
      ptr = worklist.pop ();
      if (TREE_CODE (ptr) == ADDR_EXPR)
	{
	  tree base = TREE_OPERAND (ptr, 0);
	  if (member && member (base))
	    return true;
	  if (subobject && handled_component_p (base))
	    continue;
	  while (handled_component_p (base))
	    base = TREE_OPERAND (base, 0);
	  if (TREE_CODE (base) == MEM_REF)
	    worklist.safe_push (TREE_OPERAND (base, 0));
	  continue;
	}

      if (TREE_CODE (ptr) != SSA_NAME
	  || !bitmap_set_bit (visited, SSA_NAME_VERSION (ptr)))
	continue;

      /* Running into the limit deliberately reads as a chain that may repeat
	 or step back, which is the conservative answer for every user.  */
      if (limit-- == 0)
	return true;

      gimple *stmt = SSA_NAME_DEF_STMT (ptr);
      switch (gimple_code (stmt))
	{
	case GIMPLE_PHI:
	  for (unsigned i = 0; i < gimple_phi_num_args (stmt); i++)
	    worklist.safe_push (gimple_phi_arg_def (stmt, i));
	  break;

	case GIMPLE_CALL:
	  ptr = pass_through_call (as_a <gcall *> (stmt));
	  if (ptr)
	    worklist.safe_push (ptr);
	  break;

	case GIMPLE_ASSIGN:
	  switch (gimple_assign_rhs_code (stmt))
	    {
	    case POINTER_PLUS_EXPR:
	      res = step (ptr, gimple_assign_rhs1 (stmt),
			  gimple_assign_rhs2 (stmt));
	      if (res > 0)
		return true;
	      if (res == 0)
		worklist.safe_push (gimple_assign_rhs1 (stmt));
	      break;

	    case ADDR_EXPR:
	      {
		tree base = TREE_OPERAND (gimple_assign_rhs1 (stmt), 0);
		if (member && member (base))
		  return true;
		if (subobject && handled_component_p (base))
		  break;
		while (handled_component_p (base))
		  base = TREE_OPERAND (base, 0);
		if (TREE_CODE (base) == MEM_REF)
		  {
		    res = step (ptr, TREE_OPERAND (base, 0),
				TREE_OPERAND (base, 1));
		    if (res > 0)
		      return true;
		    if (res == 0)
		      worklist.safe_push (TREE_OPERAND (base, 0));
		  }
		break;
	      }

	    case COND_EXPR:
	      worklist.safe_push (gimple_assign_rhs2 (stmt));
	      worklist.safe_push (gimple_assign_rhs3 (stmt));
	      break;

	    default:
	      if (gimple_assign_single_p (stmt)
		  || gimple_assign_unary_nop_p (stmt))
		worklist.safe_push (gimple_assign_rhs1 (stmt));
	      break;
	    }
	  break;

	default:
	  break;
	}
    }

  return false;
}

/* Return true if the constant offset OFF moves a pointer backward.  */

static bool
object_size_negative_offset_p (tree off)
{
  return (TREE_CODE (off) == INTEGER_CST
	  && compare_tree_int (off, offset_limit) > 0);
}

/* Return true if PTR is computed with a non-constant offset anywhere in its
   chain of definitions.  With NEGATIVE, only the steps that could take PTR
   below where its subobject started count: a negative constant offset, or a
   non-constant one that may be negative.  A zero-extended unsigned index can't
   be, and neither can any step before the address of a member was taken.  */

static bool
object_size_variable_offset_p (tree ptr, bool negative)
{
  return object_size_walk_steps (ptr, [negative] (tree lhs, tree, tree off)
    {
      if (TREE_CODE (off) == INTEGER_CST)
	return negative && object_size_negative_offset_p (off);

      return !negative || object_size_step_goes_back_p (lhs, off, false);
    }, negative);
}

/* Return true if PTR was computed with an offset that isn't folded, inside of
   the subobject it points into and without a folded one after it.  */

static bool
object_size_unfolded_step_p (tree ptr)
{
  return object_size_walk_steps (ptr, [] (tree lhs, tree, tree)
    {
      return object_size_offset_folded_p (SSA_NAME_DEF_STMT (lhs)) ? -1 : 1;
    }, true);
}

/* Return true if the step that gives LHS from BASE repeats, i.e., BASE is
   computed from LHS.  This walks the chain behind LHS, and the chain's other
   helpers ask this of each step of the chain for every step of the chain, which
   is too slow on a long chain unless each step is only walked once.  */

static bool
object_size_step_repeats_p (tree lhs, tree base)
{
  unsigned int version = SSA_NAME_VERSION (lhs);

  if (!bitmap_set_bit (step_repeats_known, version))
    return bitmap_bit_p (step_repeats, version);

  bool repeats = object_size_walk_steps (base, [lhs] (tree res, tree, tree)
    {
      return res == lhs;
    }, true);

  if (repeats)
    bitmap_set_bit (step_repeats, version);

  return repeats;
}

/* Return true if a step in the chain of definitions of PTR repeats.  */

static bool
object_size_chain_repeats_1 (tree ptr)
{
  return object_size_walk_steps (ptr, [] (tree lhs, tree base, tree)
    {
      return object_size_step_repeats_p (lhs, base);
    }, true);
}

/* Return object_size_chain_repeats_1 (PTR), asking it once for each SSA
   name.  */

static bool
object_size_chain_repeats_p (tree ptr)
{
  return object_size_chain_memo (CHAIN_REPEATS, ptr,
				 object_size_chain_repeats_1);
}

/* Return true if PTR may be below where its chain of definitions started by an
   amount that nothing in the chain pins down, due to a non-constant offset that
   may be negative or a negative constant in a chain that also has a step
   repeating on a cycle.  A chain of exact constants doesn't count, since its
   maximum follows the pointer step by step, but a cycle makes the maximum stand
   for the pointer before the cycle's first step only.  A non-constant offset
   that can't be negative, such as a zero-extended unsigned index, doesn't count
   either, since it only ever moves the pointer forward.  */

static bool
object_size_may_step_back_1 (tree ptr)
{
  bool negative = false;

  if (object_size_walk_steps (ptr, [&negative] (tree lhs, tree, tree off)
	{
	  negative |= object_size_negative_offset_p (off);
	  return (TREE_CODE (off) != INTEGER_CST
		  && object_size_step_goes_back_p (lhs, off, false));
	}, true))
    return true;

  return negative && object_size_chain_repeats_p (ptr);
}

/* Return object_size_may_step_back_1 (PTR), asking it once for each SSA
   name.  */

static bool
object_size_may_step_back_p (tree ptr)
{
  return object_size_chain_memo (CHAIN_MAY_STEP_BACK, ptr,
				 object_size_may_step_back_1);
}

/* Return true if the reference REF goes through a member of a union.  */

static bool
object_size_union_ref_p (tree ref)
{
  for (; handled_component_p (ref); ref = TREE_OPERAND (ref, 0))
    if (TREE_CODE (ref) == COMPONENT_REF
	&& TREE_CODE (TREE_TYPE (TREE_OPERAND (ref, 0))) != RECORD_TYPE)
      return true;

  return false;
}

/* Return true if the subobject that PTR was computed from may be in a union,
   where another member can be at the same address.  */

static bool
object_size_union_member_p (tree ptr)
{
  return object_size_chain_memo (CHAIN_UNION_MEMBER, ptr, [] (tree ptr)
    {
      return object_size_walk_steps (ptr, [] (tree, tree, tree) { return 0; },
				     true, object_size_union_ref_p);
    });
}

/* Return true if the constant CST is negative, either as a value of its type or
   as a pointer offset.  */

static bool
object_size_negative_constant_p (tree cst)
{
  return tree_int_cst_sgn (cst) < 0 || object_size_negative_offset_p (cst);
}

/* If the integer VAL is M + -1, return M.  */

static tree
object_size_decremented_value (tree val)
{
  if (TREE_CODE (val) != SSA_NAME)
    return NULL_TREE;

  gimple *stmt = SSA_NAME_DEF_STMT (val);
  if (is_gimple_assign (stmt)
      && gimple_assign_rhs_code (stmt) == PLUS_EXPR
      && integer_minus_onep (gimple_assign_rhs2 (stmt)))
    return gimple_assign_rhs1 (stmt);

  return NULL_TREE;
}

/* If the integer MASK is -M or ~(M - 1), which is how a value gets aligned to a
   multiple M that isn't a constant, return M.  */

static tree
object_size_align_mask (tree mask)
{
  if (TREE_CODE (mask) != SSA_NAME)
    return NULL_TREE;

  gimple *stmt = SSA_NAME_DEF_STMT (mask);
  if (!is_gimple_assign (stmt))
    return NULL_TREE;

  tree m = gimple_assign_rhs1 (stmt);
  if (gimple_assign_rhs_code (stmt) == BIT_NOT_EXPR)
    m = object_size_decremented_value (m);
  else if (gimple_assign_rhs_code (stmt) != NEGATE_EXPR)
    return NULL_TREE;

  return m && TREE_CODE (m) == SSA_NAME ? m : NULL_TREE;
}

/* If the integer VAL is Y + M - 1, added up in either order, return Y.  */

static tree
object_size_align_base (tree val, tree m)
{
  if (TREE_CODE (val) != SSA_NAME)
    return NULL_TREE;

  gimple *stmt = SSA_NAME_DEF_STMT (val);
  if (!is_gimple_assign (stmt) || gimple_assign_rhs_code (stmt) != PLUS_EXPR)
    return NULL_TREE;

  tree rhs1 = gimple_assign_rhs1 (stmt);
  tree rhs2 = gimple_assign_rhs2 (stmt);
  if (integer_minus_onep (rhs2))
    {
      if (TREE_CODE (rhs1) != SSA_NAME)
	return NULL_TREE;

      stmt = SSA_NAME_DEF_STMT (rhs1);
      if (!is_gimple_assign (stmt)
	  || gimple_assign_rhs_code (stmt) != PLUS_EXPR)
	return NULL_TREE;

      rhs1 = gimple_assign_rhs1 (stmt);
      rhs2 = gimple_assign_rhs2 (stmt);
      if (rhs1 == m)
	return rhs2;
      if (rhs2 == m)
	return rhs1;
      return NULL_TREE;
    }

  if (object_size_decremented_value (rhs2) == m)
    return rhs1;
  if (object_size_decremented_value (rhs1) == m)
    return rhs2;
  return NULL_TREE;
}

/* Return true if the value of the integer VAL is known to fit in the signed
   type TYPE, going by how VAL is computed.  */

static bool
object_size_value_fits_p (tree val, tree type)
{
  if (TREE_CODE (val) != SSA_NAME)
    return false;

  gimple *stmt = SSA_NAME_DEF_STMT (val);
  if (!is_gimple_assign (stmt))
    return false;

  tree rhs1 = gimple_assign_rhs1 (stmt);
  switch (gimple_assign_rhs_code (stmt))
    {
    case BIT_AND_EXPR:
      {
	tree mask = gimple_assign_rhs2 (stmt);
	return (TREE_CODE (mask) == INTEGER_CST
		&& tree_int_cst_sgn (mask) >= 0
		&& int_fits_type_p (mask, type));
      }
    CASE_CONVERT:
      return (INTEGRAL_TYPE_P (TREE_TYPE (rhs1))
	      && TYPE_UNSIGNED (TREE_TYPE (rhs1))
	      && TYPE_PRECISION (TREE_TYPE (rhs1)) < TYPE_PRECISION (type));
    default:
      return false;
    }
}

/* Return VAL with the integer conversions that define it looked through.
   If PREC isn't null, lower it to the precision of the narrowest type on the
   way, including those of VAL and of the result.  */

static tree
object_size_strip_conversions (tree val, unsigned *prec = NULL)
{
  while (TREE_CODE (val) == SSA_NAME)
    {
      if (prec)
	*prec = MIN (*prec, TYPE_PRECISION (TREE_TYPE (val)));
      gimple *stmt = SSA_NAME_DEF_STMT (val);
      if (!is_gimple_assign (stmt)
	  || !CONVERT_EXPR_CODE_P (gimple_assign_rhs_code (stmt))
	  || !INTEGRAL_TYPE_P (TREE_TYPE (gimple_assign_rhs1 (stmt))))
	break;
      val = gimple_assign_rhs1 (stmt);
    }
  return val;
}

/* If VAL, an argument of the PHI that defines RES, is RES + X with or without
   conversions in between, return X.  That's how an index steps on a cycle.
   Set *PREC to the precision of the narrowest type on the way from RES back
   to VAL, since a narrowing conversion only keeps that many low bits of the
   step: (short) (RES + 65535) is RES - 1 for a short RES.  */

static tree
object_size_induction_step (tree val, tree res, unsigned *prec)
{
  *prec = TYPE_PRECISION (TREE_TYPE (res));
  val = object_size_strip_conversions (val, prec);
  if (TREE_CODE (val) != SSA_NAME)
    return NULL_TREE;

  gimple *stmt = SSA_NAME_DEF_STMT (val);
  if (!is_gimple_assign (stmt) || gimple_assign_rhs_code (stmt) != PLUS_EXPR)
    return NULL_TREE;

  tree rhs1 = gimple_assign_rhs1 (stmt);
  tree rhs2 = gimple_assign_rhs2 (stmt);
  unsigned prec1 = *prec, prec2 = *prec;
  if (object_size_strip_conversions (rhs1, &prec1) == res)
    {
      *prec = prec1;
      return rhs2;
    }
  if (object_size_strip_conversions (rhs2, &prec2) == res)
    {
      *prec = prec2;
      return rhs1;
    }
  return NULL_TREE;
}

/* Return true if STMT loads from an automatic variable, which includes the
   function's parameters and result, named directly or through a pointer set to
   its address.  */

static bool
object_size_local_load_p (gimple *stmt)
{
  if (!gimple_assign_load_p (stmt))
    return false;

  tree base = get_base_address (gimple_assign_rhs1 (stmt));
  if (base
      && TREE_CODE (base) == MEM_REF
      && TREE_CODE (TREE_OPERAND (base, 0)) == SSA_NAME)
    {
      gimple *def = SSA_NAME_DEF_STMT (TREE_OPERAND (base, 0));
      if (gimple_assign_single_p (def)
	  && TREE_CODE (gimple_assign_rhs1 (def)) == ADDR_EXPR)
	base = get_base_address (TREE_OPERAND (gimple_assign_rhs1 (def), 0));
    }

  return base && auto_var_p (base);
}

/* Return true if the integer OFF, part of the offset of a pointer, can take the
   pointer below where it was, going by how OFF is computed.  Subtracting always
   counts, and so does anything done to a subtracted value that leaves it
   negative.  A value that's zero extended or masked down to something small
   doesn't count no matter what it was before.

   Without INDEX, OFF is being added to something, so a value of a signed type
   that may simply be negative counts as well, as does a conversion that can
   turn a non-negative value into a negative one.  An unsigned value that wasn't
   subtracted doesn't count, since it's an index that goes forward, or an index
   so large that using it is undefined.

   With INDEX, OFF is all there is to the step, so a value of a signed type that
   may be negative doesn't count unless it's added to something.  That's what
   two steps LABEL + N + C look like once they're folded into one, with N going
   below LABEL and C coming back, whereas LABEL + N on its own merely uses N as
   an index.

   LIMIT is the number of definitions left to walk, shared with the walks of
   the operands of a bitwise AND, and running out counts as stepping back.  */

static bool
object_size_offset_steps_back_1 (tree off, bool index, int &limit)
{
  auto_bitmap visited;
  auto_vec<std::pair<tree, bool>, 8> worklist;

  worklist.safe_push (std::make_pair (off, index));
  while (!worklist.is_empty ())
    {
      std::pair<tree, bool> item = worklist.pop ();
      off = item.first;
      index = item.second;
      if (TREE_CODE (off) == INTEGER_CST)
	{
	  if (object_size_negative_constant_p (off))
	    return true;
	  continue;
	}

      if (TREE_CODE (off) != SSA_NAME || !INTEGRAL_TYPE_P (TREE_TYPE (off)))
	{
	  if (!index)
	    return true;
	  continue;
	}
      if (!bitmap_set_bit (visited, 2 * SSA_NAME_VERSION (off) + index))
	continue;
      if (limit-- <= 0)
	return true;

      gimple *stmt = SSA_NAME_DEF_STMT (off);
      if (gimple_code (stmt) == GIMPLE_PHI)
	{
	  /* An index that counts up by a constant on a cycle is an ordinary
	     walk through the subobject, like a pointer that does.  Any other
	     step on the cycle is followed as a part of the index, with INDEX
	     kept, as is each value the index may start out with.  The sign of a
	     constant step is that of the bits a narrowing conversion on the
	     cycle keeps.  */
	  tree res = gimple_phi_result (stmt);
	  for (unsigned i = 0; i < gimple_phi_num_args (stmt); i++)
	    {
	      tree arg = gimple_phi_arg_def (stmt, i);
	      unsigned prec = 0;
	      tree step = (index
			   ? object_size_induction_step (arg, res, &prec)
			   : NULL_TREE);
	      if (!step)
		worklist.safe_push (std::make_pair (arg, index));
	      else if (TREE_CODE (step) != INTEGER_CST)
		worklist.safe_push (std::make_pair (step, true));
	      else if (wi::neg_p (wi::sext (wi::to_wide (step), prec)))
		return true;
	    }
	  continue;
	}

      if (is_gimple_assign (stmt))
	{
	  tree type = TREE_TYPE (off);
	  tree rhs1 = gimple_assign_rhs1 (stmt);
	  tree rhs2 = gimple_assign_rhs2 (stmt);
	  enum tree_code code = gimple_assign_rhs_code (stmt);
	  bool follow_rhs2 = true;

	  /* A local variable or a parameter that's a structure or has its
	     address taken isn't in SSA form yet when the early pass runs, so a
	     value loaded from one can be a difference that only the late pass
	     gets to see.  */
	  if (object_sizes_early && object_size_local_load_p (stmt))
	    return true;

	  switch (code)
	    {
	    case NEGATE_EXPR:
	    case MINUS_EXPR:
	    case POINTER_DIFF_EXPR:
	    case BIT_NOT_EXPR:
	      return true;
	    case PLUS_EXPR:
	      if (index)
		{
		  worklist.safe_push (std::make_pair (off, false));
		  continue;
		}
	      /* FALLTHRU */
	    case MULT_EXPR:
	    case LSHIFT_EXPR:
	      /* A signed sum or product that wraps around on overflow, as it
		 does with -fwrapv, can be negative when neither operand is, and
		 so can a signed shift to the left, which GCC defines the same
		 way.  The operands only tell the sign of the result when the
		 type doesn't wrap.  */
	      if (!index
		  && !TYPE_UNSIGNED (type)
		  && (code == LSHIFT_EXPR || TYPE_OVERFLOW_WRAPS (type))
		  && !tree_expr_nonnegative_p (off))
		return true;
	      follow_rhs2 = code != LSHIFT_EXPR;
	      break;
	    case BIT_IOR_EXPR:
	    case BIT_XOR_EXPR:
	      break;
	    case BIT_AND_EXPR:
	      {
		/* Aligning Y up to a multiple M gives at most Y + M - 1 when M
		   is nonzero, and zero otherwise.  The -1 can only step back
		   when M is zero, and then the mask clears everything.  */
		tree m = object_size_align_mask (rhs2);
		tree y = m ? object_size_align_base (rhs1, m) : NULL_TREE;
		if (!y && (m = object_size_align_mask (rhs1)))
		  y = object_size_align_base (rhs2, m);
		if (y)
		  {
		    worklist.safe_push (std::make_pair (y, false));
		    worklist.safe_push (std::make_pair (m, false));
		    continue;
		  }

		/* The result can't be negative unless both operands are, and
		   it can't be above an operand that isn't, so it goes forward
		   if either operand can't be negative.  Ask that of each
		   operand as a value added to something, since with INDEX a
		   signed value that may be negative doesn't count on its own,
		   yet (N + 5) & K is N + 5 for K = -1.  When neither operand
		   bounds the result, it may step back, and with INDEX both
		   operands are followed, so N & K of two signed indexes is
		   still taken as an index like N or K alone.  */
		if (!object_size_offset_steps_back_1 (rhs2, false, limit)
		    || !object_size_offset_steps_back_1 (rhs1, false, limit))
		  continue;
		if (!index)
		  return true;
		if (TREE_CODE (rhs2) == INTEGER_CST)
		  follow_rhs2 = false;
		break;
	      }
	    case MIN_EXPR:
	    case MAX_EXPR:
	      /* A non-negative constant bounds the unsigned minimum from above,
		 and the signed maximum from below.  */
	      if (TREE_CODE (rhs2) == INTEGER_CST
		  && !object_size_negative_constant_p (rhs2)
		  && TYPE_UNSIGNED (type) == (code == MIN_EXPR))
		continue;
	      break;
	    case COND_EXPR:
	      rhs1 = gimple_assign_rhs3 (stmt);
	      break;
	    case SSA_NAME:
	    case INTEGER_CST:
	      follow_rhs2 = false;
	      break;
	    case RSHIFT_EXPR:
	    case TRUNC_MOD_EXPR:
	    case TRUNC_DIV_EXPR:
	    case EXACT_DIV_EXPR:
	      /* An unsigned result can't be above the first operand, and
		 shifting right by at least one, dividing by more than one or
		 taking the remainder of a divisor without the top bit set
		 leaves it without the top bit.  That's only enough when the
		 type is no wider than an offset, since narrowing the result
		 can leave the top bit of the offset set.  A signed result has
		 the sign of the first operand, except for a division where it
		 also depends on the divisor.  */
	      if (TYPE_UNSIGNED (type))
		{
		  if (TREE_CODE (rhs2) == INTEGER_CST
		      && TYPE_PRECISION (type) <= TYPE_PRECISION (sizetype)
		      && (code == RSHIFT_EXPR
			  ? integer_nonzerop (rhs2)
			  : code == TRUNC_MOD_EXPR
			  ? !tree_int_cst_sign_bit (rhs2)
			  : compare_tree_int (rhs2, 1) > 0))
		    continue;
		  follow_rhs2 = false;
		}
	      else if (code == RSHIFT_EXPR || code == TRUNC_MOD_EXPR)
		follow_rhs2 = false;
	      break;
	    case LROTATE_EXPR:
	    case RROTATE_EXPR:
	      /* Rotating by zero or by the precision leaves the value as it
		 was, so only the value is followed, as for a shift to the
		 left.  */
	      follow_rhs2 = false;
	      break;
	    case REALPART_EXPR:
	      {
		/* The value of an operation that's checked for overflow is
		   the same as that of the operation itself.  */
		tree val = TREE_OPERAND (rhs1, 0);
		gimple *call = (TREE_CODE (val) == SSA_NAME
				? SSA_NAME_DEF_STMT (val) : NULL);
		if (!call
		    || !is_gimple_call (call)
		    || !gimple_call_internal_p (call))
		  goto fallback;

		switch (gimple_call_internal_fn (call))
		  {
		  case IFN_SUB_OVERFLOW:
		  case IFN_USUBC:
		    return true;
		  case IFN_ADD_OVERFLOW:
		  case IFN_UADDC:
		    index = false;
		    break;
		  case IFN_MUL_OVERFLOW:
		    break;
		  default:
		    goto fallback;
		  }

		/* The value is the result wrapped around to its type, so a
		   signed one can be negative even when no argument is
		   negative.  */
		if (!index
		    && !TYPE_UNSIGNED (type)
		    && !tree_expr_nonnegative_p (off))
		  return true;

		for (unsigned i = 0; i < gimple_call_num_args (call); i++)
		  worklist.safe_push (std::make_pair (gimple_call_arg (call, i),
						      index));
		continue;
	      }
	    CASE_CONVERT:
	      {
		tree rhs_type = TREE_TYPE (rhs1);
		if (INTEGRAL_TYPE_P (rhs_type)
		    && TYPE_UNSIGNED (rhs_type)
		    && TYPE_PRECISION (rhs_type) < TYPE_PRECISION (type))
		  continue;

		/* A non-negative value can come out of a conversion to a signed
		   type as a negative one, if it doesn't fit.  */
		if (!index
		    && !TYPE_UNSIGNED (type)
		    && (TYPE_PRECISION (type) < TYPE_PRECISION (rhs_type)
			|| (TYPE_PRECISION (type) == TYPE_PRECISION (rhs_type)
			    && TYPE_UNSIGNED (rhs_type))))
		  {
		    if (object_size_value_fits_p (rhs1, type))
		      continue;
		    return true;
		  }
		follow_rhs2 = false;
		break;
	      }
	    default:
	      goto fallback;
	    }

	  worklist.safe_push (std::make_pair (rhs1, index));
	  if (follow_rhs2)
	    worklist.safe_push (std::make_pair (rhs2, index));
	  continue;
	}

    fallback:
      if (!index && !tree_expr_nonnegative_p (off))
	return true;
    }

  return false;
}

/* Return true if the integer OFF steps back as object_size_offset_steps_back_1
   says, walking no more than a fixed number of definitions.  */

static bool
object_size_offset_steps_back_p (tree off, bool index)
{
  int limit = param_ssa_name_def_chain_limit;
  return object_size_offset_steps_back_1 (off, index, limit);
}

/* Return true if the step that adds the offset OFF to a pointer to get LHS may
   take LHS below that pointer.  The way OFF is computed doesn't tell what the
   checks before the step keep it from being, which leaves out I + 1 for an int
   I that was compared against zero, so ask for the range that OFF has at the
   step when object_size_offset_steps_back_p thinks that it may step back.  */

static bool
object_size_step_goes_back_p (tree lhs, tree off, bool index)
{
  if (!object_size_offset_steps_back_p (off, index))
    return false;

  gimple *outer_stmt = object_size_stmt;
  if (outer_stmt)
    object_size_stmt = SSA_NAME_DEF_STMT (lhs);
  bool nonnegative = object_size_index_nonnegative_p (off);
  object_size_stmt = outer_stmt;

  return !nonnegative;
}

/* Return true if the chain of definitions of PTR has a step that may have taken
   it below where it started, going by that step alone.  A non-constant offset
   counts if it may be negative, whether or not it's on a cycle.  */

static bool
object_size_chain_steps_back_1 (tree ptr)
{
  return object_size_walk_steps (ptr, [] (tree lhs, tree, tree off)
    {
      if (TREE_CODE (off) == INTEGER_CST)
	return object_size_negative_offset_p (off);

      return object_size_step_goes_back_p (lhs, off, false);
    }, true);
}

/* Return object_size_chain_steps_back_1 (PTR), asking it once for each
   SSA name.  */

static bool
object_size_chain_steps_back_p (tree ptr)
{
  return object_size_chain_memo (CHAIN_STEPS_BACK, ptr,
				 object_size_chain_steps_back_1);
}

/* Return true if the step LHS = BASE + OFF gives a pointer that may have come
   back from below its subobject, or that may be there still.  A non-constant
   offset applied in a cycle counts if it may be negative, since the steps on
   the cycle can then take the pointer below the subobject and later ones bring
   it back, as can a step backward in itself anywhere.  The cycle otherwise
   counts if the chain leading to it may be below the subobject already.  */

static bool
object_size_step_returns_p (tree lhs, tree base, tree off)
{
  if (TREE_CODE (off) != INTEGER_CST)
    {
      bool repeats = object_size_step_repeats_p (lhs, base);
      if (object_size_step_goes_back_p (lhs, off, !repeats))
	return true;

      if (repeats)
	return object_size_chain_steps_back_p (base);

      return object_size_may_step_back_p (base);
    }

  if (object_size_negative_offset_p (off))
    return object_size_chain_repeats_p (base);

  return object_size_may_step_back_p (base);
}

/* Return true if PTR is computed through a step in the function's own body
   whose offset isn't constant or which repeats, without going through the
   address of a member on the way.  Such a step is still the one in the source,
   so the dynamic size of the subobject comes out exact for it now, while the
   late pass can't tell it from a folded one.  That isn't so after an inlined
   step from a member of a union, which may have led to another member at the
   same address.  A chain too long to walk gives false.  */

static bool
object_size_own_variable_step_p (tree ptr)
{
  bool found = false;
  object_size_walk_steps (ptr, [&found] (tree lhs, tree base, tree off)
    {
      found = (!object_size_offset_folded_p (SSA_NAME_DEF_STMT (lhs))
	       && (TREE_CODE (off) != INTEGER_CST
		   || object_size_step_repeats_p (lhs, base)));
      return found;
    }, true);
  if (!found)
    return false;

  /* The steps from there on are all from the function's own body.  */
  ptr = object_size_steps_start (ptr);
  if (!object_size_union_member_p (ptr))
    return true;

  return !object_size_walk_steps (ptr, [] (tree lhs, tree, tree)
    {
      return object_size_offset_folded_p (SSA_NAME_DEF_STMT (lhs));
    }, true);
}

/* Process a __builtin_object_size or __builtin_dynamic_object_size call in
   CALL early for subobjects before any object information is lost due to
   optimization.  Insert a MIN or MAX expression of the result and
   __builtin_object_size at I so that it may be processed in the second pass.
   __builtin_dynamic_object_size is treated like __builtin_object_size here
   since we're only looking for constant bounds, except for a subobject size
   whose pointer moves by an offset from the function's own body that isn't
   constant.  */

static void
early_object_sizes_execute_one (gimple_stmt_iterator *i, gimple *call)
{
  tree ost = gimple_call_arg (call, 1);
  tree lhs = gimple_call_lhs (call);
  gcc_assert (lhs != NULL_TREE);

  if (!tree_fits_uhwi_p (ost))
    return;

  unsigned HOST_WIDE_INT object_size_type = tree_to_uhwi (ost);
  tree ptr = gimple_call_arg (call, 0);

  if (object_size_type != 1 && object_size_type != 3)
    return;

  if (TREE_CODE (ptr) != ADDR_EXPR && TREE_CODE (ptr) != SSA_NAME)
    return;

  tree type = TREE_TYPE (lhs);
  tree bytes;

  /* The late pass gives an offset that lands past the end of a subobject the
     rest of the enclosing object, since it can't tell an offset written in the
     source from several folded together.  For an offset from the function's
     own body, the dynamic size of the subobject computed now is exact and
     drops to 0 past the end, which is what the size of the subobject means.
     When the enclosing object is already known, that's the size.  Otherwise,
     use it to cap the size of the whole object, which leaves the late pass
     only the work of finding the enclosing object, as inlining this function
     may reveal.  An offset that may be negative is fine too, since a pointer
     that lands below the subobject gets the bound of the enclosing object
     here as well.  A subobject without a static size, such as a flexible
     array member, or an index into an array of structures that may be
     negative is left to the late pass.  The steps of the function's own body
     that lead to PTR are sized as one offset from the pointer they start
     from, so that pointer is the one that needs a static size.  A step that
     may take PTR below the subobject leaves the static maximum for PTR itself
     to the enclosing object, which isn't known behind a parameter, but the
     dynamic size doesn't depend on that.  */
  tree start, whole;
  if (object_size_type == 1
      && gimple_call_builtin_p (call, BUILT_IN_DYNAMIC_OBJECT_SIZE)
      && object_size_own_variable_step_p (ptr)
      && (start = object_size_steps_start (ptr))
      && !object_size_pointer_index_may_go_below_p (start, false)
      && compute_builtin_object_size (start, object_size_type, &bytes)
      && compute_builtin_object_size (ptr, OST_DYNAMIC | OST_SUBOBJECT,
				      &bytes)
      && TREE_CODE (bytes) != INTEGER_CST)
    {
      bytes = force_gimple_operand_gsi (i, fold_convert (type, bytes), true,
					NULL_TREE, true, GSI_SAME_STMT);
      if (compute_builtin_object_size (ptr, OST_DYNAMIC, &whole))
	{
	  replace_call_with_value (i, bytes);
	  return;
	}
      tree tem = make_ssa_name (type);
      gimple_call_set_lhs (call, tem);
      gimple_call_set_arg (call, 1, build_int_cst (TREE_TYPE (ost), 0));
      gimple *g = gimple_build_assign (lhs, MIN_EXPR, tem, bytes);
      gsi_insert_after (i, g, GSI_NEW_STMT);
      update_stmt (call);
      return;
    }

  /* If PTR left the subobject before its last step, the size of the whole
     object is what counts.  Ask for that one, since the late pass can't tell
     anymore if the steps are folded into one by then.  */
  if (object_size_type == 1
      && gimple_call_builtin_p (call, BUILT_IN_DYNAMIC_OBJECT_SIZE)
      && object_size_left_subobject_p (ptr))
    {
      gimple_call_set_arg (call, 1, build_int_cst (TREE_TYPE (ost), 0));
      update_stmt (call);
      return;
    }

  /* The static estimate for a non-constant offset or a pointer stepped back in
     a loop presumes that the pointer stays in the subobject.
     __builtin_dynamic_object_size can see where the pointer actually goes when
     it's expanded later, so don't let the estimate cap it.  The same goes for
     an address that indexes an array of structures with an index that may be
     negative, as in &p->a[i].x or &s.a[i].x, or a pointer stepped from one,
     where the estimate goes by the member, while the dynamic size checks the
     index.  */
  if (object_size_type == 1
      && gimple_call_builtin_p (call, BUILT_IN_DYNAMIC_OBJECT_SIZE)
      && (object_size_may_step_back_p (ptr)
	  || object_size_pointer_index_may_go_below_p (ptr, true)))
    return;

  if (!compute_builtin_object_size (ptr, object_size_type, &bytes)
      || !int_fits_type_p (bytes, type))
    return;

  tree tem = make_ssa_name (type);
  gimple_call_set_lhs (call, tem);
  enum tree_code code = object_size_type & OST_MINIMUM ? MAX_EXPR : MIN_EXPR;
  tree cst = fold_convert (type, bytes);
  gimple *g = gimple_build_assign (lhs, code, tem, cst);
  gsi_insert_after (i, g, GSI_NEW_STMT);
  update_stmt (call);
}

/* Attempt to fold one __builtin_dynamic_object_size call in CALL into an
   expression and insert it at I.  Return true if it succeeds.  */

static bool
dynamic_object_sizes_execute_one (gimple_stmt_iterator *i, gimple *call)
{
  gcc_assert (gimple_call_num_args (call) == 2);

  tree args[2];
  args[0] = gimple_call_arg (call, 0);
  args[1] = gimple_call_arg (call, 1);

  location_t loc = EXPR_LOC_OR_LOC (args[0], input_location);
  tree result_type = gimple_call_return_type (as_a <gcall *> (call));
  tree result = fold_builtin_call_array (loc, result_type,
					 gimple_call_fn (call), 2, args);

  if (!result)
    return false;

  /* fold_builtin_call_array may wrap the result inside a
     NOP_EXPR.  */
  STRIP_NOPS (result);
  gimplify_and_update_call_from_tree (i, result);

  if (dump_file && (dump_flags & TDF_DETAILS))
    {
      fprintf (dump_file, "Simplified (dynamic)\n  ");
      print_gimple_stmt (dump_file, call, 0, dump_flags);
      fprintf (dump_file, " to ");
      print_generic_expr (dump_file, result);
      fprintf (dump_file, "\n");
    }
  return true;
}

static unsigned int
object_sizes_execute (function *fun, bool early)
{
  todo = 0;
  object_sizes_early = early;
  auto_bitmap sdce_worklist;
  bool access_with_size_p = false;

  basic_block bb;
  FOR_EACH_BB_FN (bb, fun)
    {
      gimple_stmt_iterator i;
      for (i = gsi_start_bb (bb); !gsi_end_p (i); gsi_next (&i))
	{
	  tree result;
	  bool dynamic = false;

	  gimple *call = gsi_stmt (i);
	  if (gimple_call_internal_p (call, IFN_ACCESS_WITH_SIZE))
	    {
	      access_with_size_p = true;
	      continue;
	    }
	  if (gimple_call_builtin_p (call, BUILT_IN_DYNAMIC_OBJECT_SIZE))
	    dynamic = true;
	  else if (!gimple_call_builtin_p (call, BUILT_IN_OBJECT_SIZE))
	    continue;

	  tree lhs = gimple_call_lhs (call);
	  if (!lhs)
	    continue;

	  init_object_sizes ();
	  object_size_stmt = call;

	  /* If early, only attempt to fold
	     __builtin_object_size (x, 1) and __builtin_object_size (x, 3),
	     and rather than folding the builtin to the constant if any,
	     create a MIN_EXPR or MAX_EXPR of the __builtin_object_size
	     call result and the computed constant.  Do the same for
	     __builtin_dynamic_object_size too.  */
	  if (early)
	    {
	      early_object_sizes_execute_one (&i, call);
	      continue;
	    }

	  if (dynamic)
	    {
	      if (dynamic_object_sizes_execute_one (&i, call))
		continue;
	      else
		{
		  /* If we could not find a suitable size expression, lower to
		     __builtin_object_size so that we may at least get a
		     constant lower or higher estimate.  */
		  tree bosfn = builtin_decl_implicit (BUILT_IN_OBJECT_SIZE);
		  gimple_call_set_fndecl (call, bosfn);
		  update_stmt (call);

		  if (dump_file && (dump_flags & TDF_DETAILS))
		    {
		      print_generic_expr (dump_file, gimple_call_arg (call, 0),
					  dump_flags);
		      fprintf (dump_file,
			       ": Retrying as __builtin_object_size\n");
		    }
		}
	    }

	  result = gimple_fold_stmt_to_constant (call, do_valueize);

	  /* Folding the statements that use the result can work out the size
	     for another call, where the range an index has at CALL may not
	     hold.  */
	  object_size_stmt = NULL;
	  if (!result)
	    {
	      tree ost = gimple_call_arg (call, 1);

	      if (tree_fits_uhwi_p (ost))
		{
		  unsigned HOST_WIDE_INT object_size_type = tree_to_uhwi (ost);

		  if (object_size_type & OST_MINIMUM)
		    result = build_zero_cst (size_type_node);
		  else if (object_size_type < OST_END)
		    result = fold_convert (size_type_node,
					   integer_minus_one_node);
		}

	      if (!result)
		continue;
	    }

	  gcc_assert (TREE_CODE (result) == INTEGER_CST);

	  if (dump_file && (dump_flags & TDF_DETAILS))
	    {
	      fprintf (dump_file, "Simplified\n  ");
	      print_gimple_stmt (dump_file, call, 0, dump_flags);
	      fprintf (dump_file, " to ");
	      print_generic_expr (dump_file, result);
	      fprintf (dump_file, "\n");
	    }

	  /* Propagate into all uses and fold those stmts.  */
	  if (!SSA_NAME_OCCURS_IN_ABNORMAL_PHI (lhs))
	    {
	      replace_uses_by (lhs, result);
	      /* Mark lhs as being possibly DCEd. */
	      bitmap_set_bit (sdce_worklist, SSA_NAME_VERSION (lhs));
	    }
	  else
	    replace_call_with_value (&i, result);
	}
    }

  object_size_stmt = NULL;
  delete object_size_ranger;
  object_size_ranger = NULL;
  BITMAP_FREE (index_below_known);
  BITMAP_FREE (index_below);
  index_below_stmt = NULL;
  fini_object_sizes ();
  object_sizes_early = false;

  /* .ACCESS_WITH_SIZE only exists to tell this pass the size of a counted_by
     array, and its result is just its first argument.  It's a pure call, so
     until expand removes it, every other pass has to assume it reads memory
     and that any store can change its result.  That makes a loop over the
     array reload the counter after each store into it, keeps a clearing loop
     from becoming a memset and stops loads from being reused across a store
     into the array.  No __builtin_object_size call is left to read it once
     the late pass has folded them all, so replace each call with its first
     argument here.  */
  if (!early && access_with_size_p)
    FOR_EACH_BB_FN (bb, fun)
      for (gimple_stmt_iterator i = gsi_start_bb (bb); !gsi_end_p (i);
	   gsi_next (&i))
	{
	  gimple *call = gsi_stmt (i);
	  if (gimple_call_internal_p (call, IFN_ACCESS_WITH_SIZE))
	    replace_call_with_value (&i, gimple_call_arg (call, 0));
	}

  simple_dce_from_worklist (sdce_worklist);
  return todo;
}

/* Simple pass to optimize all __builtin_object_size () builtins.  */

namespace {

const pass_data pass_data_object_sizes =
{
  GIMPLE_PASS, /* type */
  "objsz", /* name */
  OPTGROUP_NONE, /* optinfo_flags */
  TV_NONE, /* tv_id */
  ( PROP_cfg | PROP_ssa ), /* properties_required */
  PROP_objsz, /* properties_provided */
  0, /* properties_destroyed */
  0, /* todo_flags_start */
  0, /* todo_flags_finish */
};

class pass_object_sizes : public gimple_opt_pass
{
public:
  pass_object_sizes (gcc::context *ctxt)
    : gimple_opt_pass (pass_data_object_sizes, ctxt)
  {}

  /* opt_pass methods: */
  opt_pass * clone () final override { return new pass_object_sizes (m_ctxt); }
  unsigned int execute (function *fun) final override
  {
    return object_sizes_execute (fun, false);
  }
}; // class pass_object_sizes

} // anon namespace

gimple_opt_pass *
make_pass_object_sizes (gcc::context *ctxt)
{
  return new pass_object_sizes (ctxt);
}

/* Early version of pass to optimize all __builtin_object_size () builtins.  */

namespace {

const pass_data pass_data_early_object_sizes =
{
  GIMPLE_PASS, /* type */
  "early_objsz", /* name */
  OPTGROUP_NONE, /* optinfo_flags */
  TV_NONE, /* tv_id */
  ( PROP_cfg | PROP_ssa ), /* properties_required */
  0, /* properties_provided */
  0, /* properties_destroyed */
  0, /* todo_flags_start */
  0, /* todo_flags_finish */
};

class pass_early_object_sizes : public gimple_opt_pass
{
public:
  pass_early_object_sizes (gcc::context *ctxt)
    : gimple_opt_pass (pass_data_early_object_sizes, ctxt)
  {}

  /* opt_pass methods: */
  unsigned int execute (function *fun) final override
  {
    return object_sizes_execute (fun, true);
  }
}; // class pass_object_sizes

} // anon namespace

gimple_opt_pass *
make_pass_early_object_sizes (gcc::context *ctxt)
{
  return new pass_early_object_sizes (ctxt);
}
