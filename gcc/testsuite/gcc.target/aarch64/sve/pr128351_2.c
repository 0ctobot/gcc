/* PR tree-optimization/128351 */
/* { dg-do compile } */
/* { dg-options "-O3 -msve-vector-bits=scalable -fdump-tree-vect-details" } */

/* The loops are guarded by M <= N, which means that the iteration count
   N - M + 1 can only wrap to zero if N is the largest value of its type.  They
   are versioned for the assumption that it isn't, so they can still use partial
   vectors.  */

unsigned long
find_unsigned (int *a, int x, unsigned long m, unsigned long n)
{
  unsigned long i;
  for (i = m; i <= n; i++)
    if (a[i] == x)
      break;
  return i;
}

long
find_signed (int *a, int x, long m, long n)
{
  long i;
  for (i = m; i <= n; i++)
    if (a[i] == x)
      break;
  return i;
}

/* { dg-final { scan-tree-dump-times "loop vectorized using variable length vectors" 2 "vect" } } */
