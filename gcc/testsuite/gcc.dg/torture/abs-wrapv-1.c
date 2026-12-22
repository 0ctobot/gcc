/* { dg-do run } */
/* { dg-additional-options "-fwrapv" } */

/* With -fwrapv, the absolute value of the most negative number is that number
   itself, so it's less than zero and than any other constant.  */

#define NI __attribute__ ((noipa))

#define TESTS(T, S, ABS, MAX)						\
NI int le_##S (T x) { return ABS (x) <= 100; }				\
NI int lt_##S (T x) { return ABS (x) < 100; }				\
NI int ge_##S (T x) { return 100 >= ABS (x); }				\
NI int le_max_##S (T x) { return ABS (x) <= MAX - 1; }			\
NI int le_neg_##S (T x) { return ABS (x) <= -5; }			\
NI int le_zero_##S (T x) { return ABS (x) <= 0; }			\
NI int lt_zero_##S (T x) { return ABS (x) < 0; }			\
NI int ge_zero_##S (T x) { return ABS (x) >= 0; }			\
NI int gt_zero_##S (T x) { return ABS (x) > 0; }			\
NI int cond_le_##S (T x) { return (x < 0 ? -x : x) <= 100; }		\
NI int neg_ge_##S (T x) { return -ABS (x) >= -100; }			\
NI int neg_le_zero_##S (T x) { return -ABS (x) <= 0; }			\
NI int neg_ge_zero_##S (T x) { return -ABS (x) >= 0; }			\
NI int neg_gt_zero_##S (T x) { return -ABS (x) > 0; }			\
									\
NI int									\
branch_le_zero_##S (T x)						\
{									\
  T y = x;								\
  if (y < 0)								\
    y = -y;								\
  if (y <= 0)								\
    return 1;								\
  return 0;								\
}									\
									\
NI int									\
branch_gt_zero_##S (T x)						\
{									\
  T y = x;								\
  if (y < 0)								\
    y = -y;								\
  if (y > 0)								\
    return 0;								\
  return 1;								\
}									\
									\
NI void									\
check_##S (T x, int min, int zero, int small, int hundred)		\
{									\
  if (le_##S (x) != (min | small | hundred)				\
      || lt_##S (x) != (min | small)					\
      || ge_##S (x) != (min | small | hundred)				\
      || le_max_##S (x) != 1						\
      || le_neg_##S (x) != min						\
      || le_zero_##S (x) != (min | zero)				\
      || lt_zero_##S (x) != min						\
      || ge_zero_##S (x) != !min					\
      || gt_zero_##S (x) != !(min | zero)				\
      || cond_le_##S (x) != (min | small | hundred)			\
      || neg_ge_##S (x) != (small | hundred)				\
      || neg_le_zero_##S (x) != 1					\
      || neg_ge_zero_##S (x) != zero					\
      || neg_gt_zero_##S (x) != 0					\
      || branch_le_zero_##S (x) != (min | zero)				\
      || branch_gt_zero_##S (x) != (min | zero))			\
    __builtin_abort ();							\
}									\
									\
NI void									\
test_##S (void)								\
{									\
  check_##S (-MAX - 1, 1, 0, 0, 0);					\
  check_##S (-MAX + 1, 0, 0, 0, 0);					\
  check_##S (-101, 0, 0, 0, 0);						\
  check_##S (-100, 0, 0, 0, 1);						\
  check_##S (-1, 0, 0, 1, 0);						\
  check_##S (0, 0, 1, 1, 0);						\
  check_##S (99, 0, 0, 1, 0);						\
  check_##S (100, 0, 0, 0, 1);						\
  check_##S (101, 0, 0, 0, 0);						\
}

TESTS (int, i, __builtin_abs, __INT_MAX__)
TESTS (long, l, __builtin_labs, __LONG_MAX__)
TESTS (long long, ll, __builtin_llabs, __LONG_LONG_MAX__)

int
main (void)
{
  test_i ();
  test_l ();
  test_ll ();
  return 0;
}
