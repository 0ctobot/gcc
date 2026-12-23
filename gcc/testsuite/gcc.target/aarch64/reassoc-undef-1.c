/* { dg-do run } */
/* { dg-options "-O2 -ftrivial-auto-var-init=pattern" } */

/* Like gcc.dg/torture/reassoc-undef-3.c, but W is the result of a built-in
   function.  The call is only removed after the first reassoc pass, which finds
   out that it shifts by zero.  */

#include <arm_neon.h>

int in[] = { 0, 0, 0, 0, 0, -__INT_MAX__ - 1, 1 };

static inline int
zero (int *q)
{
  unsigned int a = q[1], b = q[2], c = q[3], d = q[4];
  return ((a + b) + (c + d)) - (a + c) - (b + d);
}

static inline int
compare (int32x4_t w, int i, int j, int k)
{
  if (i >= 0 && i < (w[0] & 1023))
    return 2;
  if (k && j >= 0 && j < (w[0] & 255))
    return 3;
  return 1;
}

__attribute__((noipa)) int
f (int *q, int a, int i, int x)
{
  int32x4_t v;
  if (a)
    v[0] = q[a] & 255;
  v[1] = x;
  return compare (vshlq_s32 (v, vdupq_n_s32 (zero (q))), i, q[5], q[6]);
}

int
main (void)
{
  if (f (in, 0, -5, 9) != 1)
    __builtin_abort ();
  return 0;
}
