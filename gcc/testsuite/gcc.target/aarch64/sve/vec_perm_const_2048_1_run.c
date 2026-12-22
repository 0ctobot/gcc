/* { dg-do run { target aarch64_sve2048_hw } } */
/* { dg-options "-O3 -msve-vector-bits=2048" } */

#include "vec_perm_const_2048_1.c"

TEST (char)
TEST (short)

#define FILL(A, B, LEN)							\
  for (int i = 0; i < LEN; i++)						\
    {									\
      A[i] = i % 100;							\
      B[i] = 100 + i % 27;						\
      asm volatile ("" ::: "memory");					\
    }

#define CHECK(R, A, B, LEN)						\
  for (int i = 0; i < LEN; i += 8)					\
    {									\
      if (R[i] != A[i + 1] || R[i + 1] != B[i]				\
	  || R[i + 2] != B[i + 6] || R[i + 3] != A[i + 7]		\
	  || R[i + 4] != B[i + 3] || R[i + 5] != A[i + 5]		\
	  || R[i + 6] != A[i] || R[i + 7] != A[i])			\
	__builtin_abort ();						\
      asm volatile ("" ::: "memory");					\
    }

#define TEST_LOOP(TYPE)							\
  {									\
    TYPE a[N], b[N], r[N];						\
    FILL (a, b, N)							\
    merge_##TYPE (r, a, b);						\
    CHECK (r, a, b, N)							\
  }

#define TEST_SHUFFLE(TYPE, VECTOR, LEN)					\
  {									\
    VECTOR a, b, r;							\
    FILL (a, b, LEN)							\
    shuffle_##TYPE (&r, &a, &b);					\
    CHECK (r, a, b, LEN)						\
  }

int
main (void)
{
  TEST_LOOP (char)
  TEST_LOOP (short)
  TEST_LOOP (int)
  TEST_LOOP (long)
  TEST_SHUFFLE (int, vnx4si, 64)
  TEST_SHUFFLE (char, vnx16qi, 256)
  return 0;
}
