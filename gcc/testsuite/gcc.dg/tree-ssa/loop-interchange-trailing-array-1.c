/* { dg-do compile } */
/* { dg-options "-O3 -fdump-tree-linterchange-details" } */

/* An array at the end of a structure can be larger than declared, and the
   accesses through different elements of A could then overlap.  That's not the
   case as long as the index stays within the declared bounds, which it does in
   the first two functions.  */

struct S { unsigned n; unsigned short px[640]; };

void
up (struct S *a, int n)
{
  for (int j = 0; j < 640; j++)
    for (int i = 1; i < n; i++)
      a[i].px[j] = (a[i].px[j] + a[i - 1].px[j]) / 2;
}

void
shifted (struct S *a, int n)
{
  for (int j = 0; j < 320; j++)
    for (int i = 1; i < n; i++)
      a[i].px[j * 2 + 1] = (a[i].px[j * 2 + 1] + a[i - 1].px[j * 2 + 1]) / 2;
}

/* One element too many.  */

void
exceeds (struct S *a, int n)
{
  for (int j = 0; j < 641; j++)
    for (int i = 1; i < n; i++)
      a[i].px[j] = (a[i].px[j] + a[i - 1].px[j]) / 2;
}

/* The bound isn't known.  */

void
unknown (struct S *a, int n, int m)
{
  for (int j = 0; j < m; j++)
    for (int i = 1; i < n; i++)
      a[i].px[j] = (a[i].px[j] + a[i - 1].px[j]) / 2;
}

/* { dg-final { scan-tree-dump-times "is interchanged" 2 "linterchange" } } */
