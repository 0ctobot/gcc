/* PR tree-optimization/128351 */
/* { dg-do run { target avx512bw } } */
/* { dg-options "-O3 -mavx512bw -mprefer-vector-width=512 --param vect-partial-vector-usage=2" } */

#include "avx512bw-check.h"

/* The load of P[0] for the early exit has a gap after it, so the last iteration
   is left to the scalar epilogue.  With just one iteration, there is nothing to
   do for the vector loop, which must not take its count of 0 for one that
   wrapped.  */

#define COPY(NAME, TYPE, COUNT)					\
  __attribute__((noipa)) int					\
  NAME (TYPE *restrict p, TYPE *restrict q, TYPE key, COUNT n)	\
  {								\
    do								\
      {								\
	if (p[0] == key)					\
	  return 1;						\
	q[0] = p[0] + 1;					\
	q[1] = p[1] + 2;					\
	q[2] = p[2] + 3;					\
	q[3] = p[3] + 4;					\
	p += 4;							\
	q += 4;							\
      }								\
    while (--n);						\
    return 0;							\
  }

COPY (short_u32, short, unsigned int)
COPY (short_u64, short, unsigned long long)
COPY (int_u32, int, unsigned int)
COPY (int_u64, int, unsigned long long)

#define CHECK(NAME, TYPE)					\
  do								\
    {								\
      static TYPE a[1024] __attribute__((aligned (256)));	\
      static TYPE b[1024] __attribute__((aligned (256)));	\
      a[400] = 9;						\
      if (NAME (a, b, 9, 1) != 0)				\
	__builtin_abort ();					\
      for (int i = 0; i < 1024; i++)				\
	if (b[i] != (i < 4 ? i + 1 : 0))			\
	  __builtin_abort ();					\
    }								\
  while (0)

static void
avx512bw_test (void)
{
  CHECK (short_u32, short);
  CHECK (short_u64, short);
  CHECK (int_u32, int);
  CHECK (int_u64, int);
}
