/* { dg-do run { target avx512f } } */
/* { dg-options "-O3 -mavx512f -mtune=silvermont -mprefer-vector-width=512 -fno-vect-cost-model --param vect-partial-vector-usage=2" } */

#include "avx512f-check.h"

/* These loops align their stores by masking out the first lanes of the first
   vector iteration, which has more than one mask.  The lanes after those have
   to be active for as many iterations as the scalar loop has.  */

#define N 128

long long a[N] __attribute__ ((aligned (64)));
long long b[N] __attribute__ ((aligned (64)));
int c[N] __attribute__ ((aligned (64)));
int d[N] __attribute__ ((aligned (64)));

/* The misalignment is a constant.  */

__attribute__ ((noipa)) void
f1 (unsigned n)
{
  for (unsigned i = 0; i < n; i++)
    a[i + 3] = b[i + 3] + i;
}

/* The misalignment is only known at run time.  */

__attribute__ ((noipa)) void
f2 (long long *p, unsigned n)
{
  for (unsigned i = 0; i < n; i++)
    p[i] += i;
}

/* Every iteration has two lanes, and the lanes to mask out don't fit in the
   first mask.  */

__attribute__ ((noipa)) void
f3 (unsigned n)
{
  for (unsigned i = 0; i < n; i++)
    {
      c[2 * i + 6] = d[2 * i + 6] + i;
      c[2 * i + 7] = d[2 * i + 7] - 1;
    }
}

static void
init (void)
{
  for (int i = 0; i < N; i++)
    {
      a[i] = c[i] = -1;
      b[i] = d[i] = 5 * i;
    }
}

static void
avx512f_test (void)
{
  for (int n = 1; n < 40; n++)
    {
      init ();
      f1 (n);
      for (int i = 0; i < N; i++)
	if (a[i] != (i >= 3 && i < n + 3 ? 5 * i + i - 3 : -1))
	  __builtin_abort ();

      for (int k = 0; k < 8; k++)
	{
	  init ();
	  f2 (b + k, n);
	  for (int i = 0; i < N; i++)
	    if (b[i] != 5 * i + (i >= k && i < n + k ? i - k : 0))
	      __builtin_abort ();
	}

      init ();
      f3 (n);
      for (int i = 0; i < N; i++)
	if (c[i] != (i >= 6 && i < 2 * n + 6
		     ? 5 * i + (i & 1 ? -1 : (i - 6) / 2) : -1))
	  __builtin_abort ();
    }
}
