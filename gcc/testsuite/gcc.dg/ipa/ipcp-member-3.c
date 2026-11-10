/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-optimized" } */

/* A function that passes on the address of a structure's first member passes
   the address of the structure as well, so IPA-CP must still find the function
   pointer in the constant table and turn the indirect call into a direct
   one.  */

struct base
{
  int kind;
  int (*op) (int);
};

struct derived
{
  struct base b;
  int c;
};

extern int add (int);
extern int sub (int);
extern void observe (int);

static const struct derived tbl[2] = { { { 1, add }, 5 }, { { 2, sub }, 6 } };

static __attribute__ ((noinline)) int
run (const struct base *b, int x)
{
  observe (x);
  for (int i = 0; i < 3; i++)
    observe (b->kind);
  return b->op (x) + b->kind;
}

static __attribute__ ((noinline)) int
pass_on (const struct derived *d, int x)
{
  observe (x + 1);
  return run (&d->b, x);
}

int
caller (int x)
{
  return pass_on (&tbl[1], x);
}

/* { dg-final { scan-tree-dump " = sub \\(" "optimized" } } */
