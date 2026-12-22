/* { dg-do run { target aarch64_sve_hw } } */
/* { dg-options "-O3 -fno-vect-cost-model" } */

#include "strided_neg_step_1.c"

#define CHECK(T)							\
  for (int i = 0; i < N; i++)						\
    a_##T[i] = i % 7, b_##T[i] = i % 5;					\
  load_##T (n);								\
  for (int i = 0; i < N; i++)						\
    if (b_##T[i] != (i < n ? (2 * i + 3) % 7 + 1 : i % 5))		\
      __builtin_abort ();						\
  for (int i = 0; i < N; i++)						\
    b_##T[i] = i % 5;							\
  store_##T (n);							\
  update_##T (n);							\
  for (int i = 0; i < N; i++)						\
    {									\
      int x = i % 5;							\
      if (i % 2 && i >= 3 && i < 2 * n + 3)				\
	x = (i - 3) / 2 % 7 + 1;					\
      if (i % 2 && i < 2 * n + 1)					\
	x += i / 2 % 7;							\
      if (b_##T[i] != x)						\
	__builtin_abort ();						\
    }

int
main (void)
{
  for (int n = 0; n <= 500; n++)
    {
      CHECK (char)
      CHECK (short)
      CHECK (int)
      CHECK (float)
    }
  return 0;
}
