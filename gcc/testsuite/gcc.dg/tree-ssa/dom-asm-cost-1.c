/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-optimized" } */

/* X and Y are equal where the result is computed.  DOM uses Y for it because
   the asm takes several lines, although only one of them adds an instruction to
   the function.  */

int sum;

int
f (int a, int b, int c)
{
  int x, y;
  asm ("mov\t%1, %0\n\t"
       ".pushsection .discard, \"a\"\n\t"
       ".long\t0\n\t"
       ".popsection"
       : "=r" (x) : "r" (c));
  y = a + b;
  sum = y;
  if (x == y)
    return x * 5;
  return 0;
}

/* { dg-final { scan-tree-dump {= y_[0-9]+ \* 5;} "optimized" } } */
