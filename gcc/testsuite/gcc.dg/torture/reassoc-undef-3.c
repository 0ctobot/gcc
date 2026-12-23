/* { dg-do run } */
/* { dg-additional-options "-Wno-psabi -ftrivial-auto-var-init=pattern" } */

/* The first element of W only holds the pattern, which is as good as undefined.
   Nothing uses it since I and J are negative.  This must not turn into a single
   unsigned comparison of J and W[0] & 255, which uses it in any case.  The mask
   doesn't help, because it's removed once W[0] is known to be either undefined
   or a value from 0 to 255.  */

typedef int V __attribute__ ((vector_size (4 * sizeof (int))));

int in[] = { 0, 0, 0, 0, 0, -__INT_MAX__ - 1, 1 };

/* This is always zero, but only the first reassoc pass finds that out.  */

static inline int
zero (int *q)
{
  unsigned int a = q[1], b = q[2], c = q[3], d = q[4];
  return ((a + b) + (c + d)) - (a + c) - (b + d);
}

static inline int
compare (V w, int i, int j, int k)
{
  if (i >= 0 && i < (w[0] & 1023))
    return 2;
  if (k && j >= 0 && j < (w[0] & 255))
    return 3;
  return 1;
}

__attribute__((noipa)) int
before (int *q, int a, int i, int x)
{
  V v;
  if (a)
    v[0] = q[a] & 255;
  v[1] = x;
  return compare (v ^ zero (q), i, q[5], q[6]);
}

__attribute__((noipa)) int
after (int *q, int a, int i, int x)
{
  V v;
  v[1] = x;
  if (a)
    v[0] = q[a] & 255;
  return compare (v ^ zero (q), i, q[5], q[6]);
}

__attribute__((noipa)) int
whole (int *q, int a, int i, int x)
{
  V v;
  if (a)
    v = (V) { q[a] & 255, 1, 2, 3 };
  return compare (v >> zero (q), i, q[5], q[6]);
}

int
main (void)
{
  if (before (in, 0, -5, 9) != 1)
    __builtin_abort ();
  if (after (in, 0, -5, 9) != 1)
    __builtin_abort ();
  if (whole (in, 0, -5, 9) != 1)
    __builtin_abort ();
  return 0;
}
