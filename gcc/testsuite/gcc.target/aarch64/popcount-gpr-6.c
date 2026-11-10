/* { dg-do compile } */
/* { dg-options "-O2 -march=armv8-a+nosimd -fdump-tree-optimized" } */

/* The floating-point sum keeps the loop, so counting the bits a second time
   after it takes more instructions than the counter in the loop.  */

int
count_and_sum (unsigned long x, double *p)
{
  int n = 0;
  double sum = 0;
  while (x)
    {
      x &= x - 1;
      sum += 1.5;
      n++;
    }
  *p = sum;
  return n;
}

/* { dg-final { scan-tree-dump-not {\.POPCOUNT|__builtin_popcount} "optimized" } } */
