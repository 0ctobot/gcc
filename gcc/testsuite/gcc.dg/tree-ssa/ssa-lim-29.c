/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-lim2-details -Wno-psabi" } */

/* Only two elements of V are set, which is why it counts as maybe undefined.
   The product is still computed in front of the loop, even though only some
   iterations use it.  */

typedef int V __attribute__ ((vector_size (4 * sizeof (int))));

int
f (const int *c, int n, int a, int b, V x)
{
  V v;
  int s = 0;

  v[0] = a;
  v[1] = b;
  for (int i = 0; i < n; i++)
    if (c[i])
      {
	V p = v * x;
	s += p[0] + p[1] * c[i];
      }
  return s;
}

/* { dg-final { scan-tree-dump "Moving statement \[^\r\n\]* \\* " "lim2" } } */
