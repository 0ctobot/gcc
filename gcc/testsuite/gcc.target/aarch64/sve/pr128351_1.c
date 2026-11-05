/* PR tree-optimization/128351 */
/* { dg-do compile } */
/* { dg-options "-O3 -msve-vector-bits=scalable" } */

/* The iteration count N + 1 wraps to zero if N is the largest value of its
   type.  The loop is versioned for the assumption that it isn't, so its count
   is known to be nonzero there and it can still use partial vectors.  */

unsigned long
find (int *a, int x, unsigned long n)
{
  unsigned long i;
  for (i = 0; i <= n; i++)
    if (a[i] == x)
      break;
  return i;
}

/* { dg-final { scan-assembler {\twhilelo\tp[0-9]+\.d} } } */
