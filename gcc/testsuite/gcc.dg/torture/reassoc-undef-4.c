/* { dg-do run } */
/* { dg-additional-options "-Wno-psabi -ftrivial-auto-var-init=pattern" } */

/* This is like reassoc-undef-3.c, but every function here sets elements of a
   vector four times.  The first element still only holds the pattern in the
   end, so the vector may not count as defined.  */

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

static inline V
set (V v, int x, int i)
{
  v[i] = x;
  return v;
}

/* Every element is set, but the first one to an undefined value.  */

__attribute__((noipa)) int
first (int *q, int a, int i, int x)
{
  int u;
  V v;
  if (a)
    u = q[a] & 255;
  v[0] = u;
  v[1] = v[2] = v[3] = x;
  return compare (v ^ zero (q), i, q[5], q[6]);
}

/* Do the same with functions that pass V by value.  Here, the uses of V are
   followed up to the last element before U is found to be undefined.  */

__attribute__((noipa)) int
late (int *q, int a, int i, int x)
{
  int u;
  V v;
  if (a)
    u = q[a] & 255;
  v = set (v, u, 0);
  v = set (v, x, 1);
  v = set (v, x, 2);
  v = set (v, x, 3);
  return compare (v ^ zero (q), i, q[5], q[6]);
}

/* The second element is set twice, and the first one only if A isn't zero.  */

__attribute__((noipa)) int
twice (int *q, int a, int i, int x)
{
  V v;
  if (a)
    v[0] = q[a] & 255;
  v[1] = x;
  v[2] = x + q[1];
  v[3] = x + q[2];
  v[1] += v[2] * q[3];
  return compare (v ^ zero (q), i, q[5], q[6]);
}

int
main (void)
{
  if (first (in, 0, -5, 9) != 1)
    __builtin_abort ();
  if (late (in, 0, -5, 9) != 1)
    __builtin_abort ();
  if (twice (in, 0, -5, 9) != 1)
    __builtin_abort ();
  return 0;
}
