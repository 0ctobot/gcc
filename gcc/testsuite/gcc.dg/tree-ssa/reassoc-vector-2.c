/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-optimized -Wno-psabi" } */

/* A vector is defined once all of its elements are set, even if it was used
   before that.  Therefore, reassoc has to see that the two sums are the same.
   The scalars in them are elements of what's computed from the vector.  */

typedef unsigned int V __attribute__ ((vector_size (4 * sizeof (int))));

unsigned int
f (unsigned int a, unsigned int b, unsigned int c, unsigned int d,
   unsigned int e, V x, V *p)
{
  V v;

  v[0] = a;
  v[1] = b;
  *p = v + x;
  v[2] = c;
  v[3] = d;
  v += x;
  return ((v[0] + e) + v[1]) ^ ((v[0] + v[1]) + e);
}

/* { dg-final { scan-tree-dump "return 0;" "optimized" } } */
