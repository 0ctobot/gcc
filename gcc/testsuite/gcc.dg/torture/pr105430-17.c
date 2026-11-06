/* PR c/105430 */
/* { dg-do run } */
/* { dg-options "-Wno-override-init" } */

/* A designator for another member of a union drops the value that a braced list
   gave the union earlier, so the bytes that the new member doesn't set are
   zero.  A list with a call in it makes no difference, neither in a struct
   literal nor when a range designator gives it to several elements.  */

extern void abort (void);

struct op
{
  int type;
  union
  {
    unsigned long long imm;
    struct { unsigned char reg, scale; short off; } r;
  } v;
};
struct insn { int len; struct op op; };
union U { unsigned long long l; unsigned char c[8]; };

static int calls;

__attribute__ ((noipa)) unsigned long long
get (void)
{
  calls++;
  return 0x1122334455667788ull;
}

__attribute__ ((noipa)) void
range_of_structs (struct op *p)
{
  struct op a[4] = { [0 ... 3] = { .type = 1, .v = { .imm = get () } },
		     [2].type = 2, [2].v.r.reg = 5 };
  __builtin_memcpy (p, a, sizeof a);
}

__attribute__ ((noipa)) void
range_of_members (struct op *p)
{
  struct op a[4] = { [0 ... 3].type = 1, [0 ... 3].v = { .imm = get () },
		     [2].type = 2, [2].v.r.reg = 5 };
  __builtin_memcpy (p, a, sizeof a);
}

__attribute__ ((noipa)) void
range_of_unions (union U *p)
{
  union U a[3] = { [0 ... 2] = { .l = get () }, [1].c[0] = 5 };
  __builtin_memcpy (p, a, sizeof a);
}

__attribute__ ((noipa)) struct insn
struct_literal (void)
{
  struct insn i = { .len = 3,
		    .op = (struct op) { .type = 1, .v = { .imm = get () } },
		    .op.v.r.reg = 5 };
  return i;
}

static void
check_op (const struct op *p, int type)
{
  if (p->type != type)
    abort ();
  if (type == 2 ? (p->v.r.reg != 5 || p->v.r.scale != 0 || p->v.r.off != 0)
		: p->v.imm != 0x1122334455667788ull)
    abort ();
}

int
main (void)
{
  struct op a[4];
  range_of_structs (a);
  for (int i = 0; i < 4; i++)
    check_op (&a[i], i == 2 ? 2 : 1);

  range_of_members (a);
  for (int i = 0; i < 4; i++)
    check_op (&a[i], i == 2 ? 2 : 1);

  union U u[3];
  range_of_unions (u);
  if (u[0].l != 0x1122334455667788ull || u[2].l != u[0].l || u[1].c[0] != 5)
    abort ();
  for (int i = 1; i < 8; i++)
    if (u[1].c[i] != 0)
      abort ();

  struct insn i = struct_literal ();
  if (i.len != 3 || i.op.type != 1 || i.op.v.r.reg != 5 || i.op.v.r.scale != 0
      || i.op.v.r.off != 0)
    abort ();

  if (calls != 4)
    abort ();
  return 0;
}
