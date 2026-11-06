/* { dg-do compile } */
/* { dg-options "-O3 -fstrict-flex-arrays=3 -fdump-tree-linterchange-details" } */

/* With -fstrict-flex-arrays=3, an array of 640 elements at the end of a
   structure isn't larger than declared, so its index needn't be known.  */

struct S { unsigned n; unsigned short px[640]; };

void
unknown (struct S *a, int n, int m)
{
  for (int j = 0; j < m; j++)
    for (int i = 1; i < n; i++)
      a[i].px[j] = (a[i].px[j] + a[i - 1].px[j]) / 2;
}

/* { dg-final { scan-tree-dump-times "is interchanged" 1 "linterchange" } } */
