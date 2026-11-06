/* { dg-do compile } */
/* { dg-options "-O3 --param unroll-jam-min-percent=0 -fdump-tree-unrolljam-details" } */
/* { dg-require-effective-target int32plus } */

/* An array at the end of a structure can be larger than declared, and the
   accesses through different elements of A could then overlap.  That's not the
   case as long as the index stays within the declared bounds, which it does in
   the first two functions, going up in one of them and down in the other.  */

struct S { long n; double d[128]; };

void
up (struct S *a, int n)
{
  for (int j = 0; j < 127; j++)
    for (int i = 0; i < n; i++)
      a[i].d[j] = a[i].d[j + 1] + 1;
}

void
down (struct S *a, int n)
{
  for (__SIZE_TYPE__ j = 0; j < 127; j++)
    for (int i = 0; i < n; i++)
      a[i].d[127 - j] = a[i].d[126 - j] + 1;
}

/* One element too many at the end of the array.  */

void
above (struct S *a, int n)
{
  for (int j = 0; j < 128; j++)
    for (int i = 0; i < n; i++)
      a[i].d[j] = a[i].d[j + 1] + 1;
}

/* One element too many at the start of the array.  */

void
below (struct S *a, int n)
{
  for (int j = 0; j < 128; j++)
    for (int i = 0; i < n; i++)
      a[i].d[127 - j] = a[i].d[126 - j] + 1;
}

/* { dg-final { scan-tree-dump-times "applying unroll and jam" 2 "unrolljam" } } */
