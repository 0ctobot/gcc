/* { dg-do run { target aarch64_sve256_hw } } */
/* { dg-options "-O2 -msve-vector-bits=256" } */

#include "init_14.c"

#define CHECK(vector, ...)						\
  do									\
    {									\
      vnx4si v = vector;						\
      int expected[] = { __VA_ARGS__ };					\
      for (int i = 0; i < 8; i++)					\
	if (v[i] != expected[i])					\
	  __builtin_abort ();						\
    }									\
  while (0)

int
main (void)
{
  CHECK (odd (10, 11, 12, 13), 10, 0, -3, 1, 11, 12, 13, 1);
  CHECK (even (10, 11, 12, 13), 0, 10, 1, -3, 12, 11, 1, 13);
  return 0;
}
