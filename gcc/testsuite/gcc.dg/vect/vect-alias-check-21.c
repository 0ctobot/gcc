/* { dg-do run } */

/* The overlap checks for q[0], which doesn't move, and q[-i], which moves down,
   can be merged.  The combined check has to cover all elements of q[-i].  */

#include "tree-vect.h"

#define N 100
#define DIST 32

int a[N * 2 + DIST], b[N * 2 + DIST];

__attribute__((noipa)) void
test (int *p, int *q)
{
  for (int i = 0; i < N; i++)
    p[i] = q[0] + q[-i];
}

__attribute__((noipa)) void
reference (int *p, int *q)
{
#pragma GCC novector
  for (int i = 0; i < N; i++)
    {
      p[i] = q[0] + q[-i];
      asm volatile ("" ::: "memory");
    }
}

int
main (void)
{
  check_vect ();

  /* P starts below Q in all cases, and the two overlap in most of them.  */
  for (int d = 0; d < N + DIST; d++)
    {
#pragma GCC novector
      for (int i = 0; i < N * 2 + DIST; i++)
	a[i] = b[i] = i * 7 + 1;
      test (a + N + DIST - d, a + N + DIST);
      reference (b + N + DIST - d, b + N + DIST);
#pragma GCC novector
      for (int i = 0; i < N * 2 + DIST; i++)
	if (a[i] != b[i])
	  abort ();
    }
  return 0;
}
