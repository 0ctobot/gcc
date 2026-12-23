/* { dg-do run { target sse2_runtime } } */
/* { dg-options "-O2 -msse2 -ftrivial-auto-var-init=pattern" } */

/* Like gcc.dg/torture/reassoc-undef-3.c, but W is the result of a built-in
   function.  The call is only removed after the first reassoc pass, which finds
   out that it shifts by zero.  */

#include <emmintrin.h>

int in[] = { 0, 0, 0, 0, 0, -__INT_MAX__ - 1, 1 };

static inline int
zero (int *q)
{
  unsigned int a = q[1], b = q[2], c = q[3], d = q[4];
  return ((a + b) + (c + d)) - (a + c) - (b + d);
}

static inline int
compare (__m128i w, int i, int j, int k)
{
  if (i >= 0 && i < (((__v4si) w)[0] & 1023))
    return 2;
  if (k && j >= 0 && j < (((__v4si) w)[0] & 255))
    return 3;
  return 1;
}

__attribute__((noipa)) int
unset (int *q, int a, int i)
{
  __m128i v;
  if (a)
    v = _mm_cvtsi32_si128 (q[a] & 255);
  return compare (_mm_srai_epi32 (v, zero (q)), i, q[5], q[6]);
}

__attribute__((noipa)) int
undefined (int *q, int a, int i)
{
  __m128i v = _mm_undefined_si128 ();
  if (a)
    v = _mm_cvtsi32_si128 (q[a] & 255);
  return compare (_mm_srai_epi32 (v, zero (q)), i, q[5], q[6]);
}

int
main (void)
{
  if (unset (in, 0, -5) != 1)
    __builtin_abort ();
  if (undefined (in, 0, -5) != 1)
    __builtin_abort ();
  return 0;
}
