/* { dg-do run } */
/* { dg-additional-options "-Wno-psabi -ftrivial-auto-var-init=pattern" } */

/* The first element of W only holds the pattern, which is as good as undefined.
   Nothing uses it since J is zero.  The selection between W[0] & 1 and 1 must
   not become an operation on both of them.  The mask doesn't help, because it's
   removed once W[0] is known to be either undefined or a value from 0 to 1.  */

typedef int V __attribute__ ((vector_size (4 * sizeof (int))));

int in[] = { 0, 0, 0, 0, 0, 0, 1 };

/* This is always zero, but only the first reassoc pass finds that out.  */

static inline int
zero (int *q)
{
  unsigned int a = q[1], b = q[2], c = q[3], d = q[4];
  return ((a + b) + (c + d)) - (a + c) - (b + d);
}

__attribute__((noipa)) int
f (int *q, int a, int i, int x)
{
  int j = q[5], k = q[6];
  V v;
  if (a)
    v[0] = q[a] & 1;
  v[1] = x;
  V w = v ^ zero (q);
  if (i >= 0 && i < (w[0] & 1023))
    return 2;
  if (k)
    return j > 0 ? w[0] & 1 : 1;
  return 1;
}

int
main (void)
{
  if (f (in, 0, -5, 9) != 1)
    __builtin_abort ();
  return 0;
}
