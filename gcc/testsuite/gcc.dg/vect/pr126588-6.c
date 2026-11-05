/* PR tree-optimization/126588 */
/* { dg-additional-options "-O3 -fopenmp-simd" } */

#include "tree-vect.h"

/* The pragmas rule out dependences between different iterations.  A loop that
   only runs once doesn't have any, and one that only reads *P in the iteration
   that stores to it doesn't either.  The read still comes after some of the
   stores in its iteration and has to see what they stored, even though the read
   on its own doesn't move from one iteration to the next.  */

#define N 16

__attribute__((noipa)) void
one_ivdep (int *a, int *b, int *p, int n)
{
#pragma GCC ivdep
  for (int i = 0; i < n; i++)
    {
      a[4 * i] = b[4 * i];
      a[4 * i + 1] = b[4 * i + 1];
      int t = *p;
      a[4 * i + 2] = b[4 * i + 2] + t;
      a[4 * i + 3] = b[4 * i + 3] + t;
    }
}

__attribute__((noipa)) void
one_simd (int *a, int *b, int *p, int n)
{
#pragma omp simd
  for (int i = 0; i < n; i++)
    {
      a[4 * i] = b[4 * i];
      a[4 * i + 1] = b[4 * i + 1];
      int t = *p;
      a[4 * i + 2] = b[4 * i + 2] + t;
      a[4 * i + 3] = b[4 * i + 3] + t;
    }
}

__attribute__((noipa)) void
conditional (int *a, int *b, int *c, int *p, int n)
{
#pragma GCC ivdep
  for (int i = 0; i < n; i++)
    {
      a[2 * i] = b[i];
      int t = c[i] ? *p : 0;
      a[2 * i + 1] = t;
    }
}

int
main (void)
{
  int a[4 * N], b[4 * N], c[N];

  check_vect ();

#pragma GCC novector
  for (int i = 0; i < 4 * N; i++)
    {
      a[i] = 100 + i;
      b[i] = 200 + i;
    }
  one_ivdep (a, b, a, 1);
  if (a[0] != 200 || a[1] != 201 || a[2] != 402 || a[3] != 403)
    __builtin_abort ();

  a[0] = 100;
  one_simd (a, b, a, 1);
  if (a[0] != 200 || a[1] != 201 || a[2] != 402 || a[3] != 403)
    __builtin_abort ();

#pragma GCC novector
  for (int i = 0; i < N; i++)
    c[i] = i == 5;
  conditional (a, b, c, &a[2 * 5], N);
#pragma GCC novector
  for (int i = 0; i < N; i++)
    if (a[2 * i] != 200 + i || a[2 * i + 1] != (i == 5 ? 205 : 0))
      __builtin_abort ();

  return 0;
}
