/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-optimized -Wno-psabi" } */

/* V starts out undefined since it's filled one element at a time.  Reassoc can
   reassociate a vector no matter whether it may be undefined.  Therefore, it
   has to see that the three sums are the same.  */

typedef unsigned int V __attribute__ ((vector_size (4 * sizeof (int))));

V
f (unsigned int a, unsigned int b, unsigned int c, unsigned int d, V x, V y)
{
  V v;

  v[0] = a;
  v[1] = b;
  v[2] = c;
  v[3] = d;
  return ((v + x) + y) ^ ((v + y) + x) ^ ((x + y) + v);
}

/* { dg-final { scan-tree-dump-not " \\^ " "optimized" } } */
