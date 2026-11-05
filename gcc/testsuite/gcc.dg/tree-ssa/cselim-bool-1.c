/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-optimized" } */

/* Each flag holds a valid _Bool when it's set conditionally, since false was
   stored to it before.  The conditional stores can then become unconditional
   without hiding the values of the flags from the reads that follow.  */

struct S { _Bool a, b; };

int
f (struct S *restrict p, int x, int y)
{
  p->a = 0;
  p->b = 0;
  if (x > 3)
    p->a = 1;
  if (y > 5)
    p->b = 1;
  return p->a + 2 * p->b;
}

/* { dg-final { scan-tree-dump-not {= [^;\n]*(->|MEM|\*p_)} "optimized" } } */
/* { dg-final { scan-tree-dump-not "if " "optimized" } } */
