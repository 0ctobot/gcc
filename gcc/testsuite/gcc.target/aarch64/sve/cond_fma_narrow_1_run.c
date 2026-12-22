/* { dg-do run { target aarch64_sve_hw } } */
/* { dg-options "-O3" } */

#include "cond_fma_narrow_1.c"

#define N 99

#define TEST_LOOPS(NAME, NARROW, WIDE)					\
  {									\
    NARROW r1[N], r2[N];						\
    WIDE k[N], a[N], b[N], c[N];					\
    for (int i = 0; i < N; i++)						\
      {									\
	k[i] = i % 3 ? 7 : i;						\
	a[i] = i * 5 - 70;						\
	b[i] = 90 - i * 3;						\
	c[i] = i * 300 + 1;						\
	asm volatile ("" ::: "memory");					\
      }									\
    add_##NAME (r1, k, a, b, c, N);					\
    sub_##NAME (r2, k, a, b, c, N);					\
    for (int i = 0; i < N; i++)						\
      {									\
	WIDE prod = a[i] * b[i];					\
	if (r1[i] != (NARROW) (k[i] == 7 ? c[i] + prod : b[i])		\
	    || r2[i] != (NARROW) (k[i] == 7 ? c[i] - prod : b[i]))	\
	  __builtin_abort ();						\
	asm volatile ("" ::: "memory");					\
      }									\
  }

int
main (void)
{
  TEST_ALL (TEST_LOOPS)
  return 0;
}
