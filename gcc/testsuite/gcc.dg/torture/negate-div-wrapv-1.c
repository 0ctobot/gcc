/* { dg-do run { target int32plus } } */
/* { dg-additional-options "-fwrapv" } */

/* A negated or subtracted quotient can't be computed with a negated variable
   divisor.  If the divisor is 1, the lowest number would be divided by -1,
   which traps on some targets.  If it's the lowest number, negating it doesn't
   change its sign.  */

#define NI __attribute__ ((noipa))
#define INT_MIN (-__INT_MAX__ - 1)
#define LLONG_MIN (-__LONG_LONG_MAX__ - 1)

typedef int v4si __attribute__ ((vector_size (4 * sizeof (int))));

NI int minus (int a, int c, int d) { return -(a / (c - d)); }
NI int negate (int a, int b) { return -(a / -b); }
NI int subtract (int a, int b, int c) { return c - a / (b - c); }
NI long long minus_ll (long long a, long long c, long long d) { return -(a / (c - d)); }
NI long long negate_ll (long long a, long long b) { return -(a / -b); }
NI v4si negate_vec (v4si a, v4si b) { return -(a / -b); }
NI v4si constant_vec (v4si a) { return -(a / (v4si) { 1, 2, 3, 4 }); }

int
main (void)
{
  if (minus (INT_MIN, 5, 4) != INT_MIN
      || minus (INT_MIN, INT_MIN, 0) != -1
      || minus (-100, 9, 2) != 14
      || negate (INT_MIN, -1) != INT_MIN
      || negate (INT_MIN, INT_MIN) != -1
      || negate (100, 7) != 14
      || subtract (INT_MIN, 8, 7) != INT_MIN + 7
      || subtract (100, 9, 2) != -12
      || minus_ll (LLONG_MIN, 5, 4) != LLONG_MIN
      || minus_ll (LLONG_MIN, LLONG_MIN, 0) != -1
      || negate_ll (LLONG_MIN, -1) != LLONG_MIN
      || negate_ll (LLONG_MIN, LLONG_MIN) != -1)
    __builtin_abort ();

  v4si v = negate_vec ((v4si) { INT_MIN, INT_MIN, 100, -100 },
		       (v4si) { -1, INT_MIN, 7, 7 });
  if (v[0] != INT_MIN || v[1] != -1 || v[2] != 14 || v[3] != -14)
    __builtin_abort ();
  v = constant_vec ((v4si) { INT_MIN, INT_MIN, INT_MIN, INT_MIN });
  if (v[0] != INT_MIN || v[1] != -(INT_MIN / 2) || v[2] != -(INT_MIN / 3)
      || v[3] != -(INT_MIN / 4))
    __builtin_abort ();
  return 0;
}
