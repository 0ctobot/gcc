/* { dg-do compile } */
/* { dg-options "-O3 --param unroll-jam-min-percent=0 -fdump-tree-unrolljam-details" } */
/* { dg-require-effective-target int32plus } */

/* With a row step M of zero, all iterations of the inner loop use the same row,
   and unroll and jam would let an iteration of the inner loop read an element
   before the previous one has stored it.  The guards of the first three
   functions rule that out.  */

double g[400][400];

void
positive (long m, long n)
{
  if (m <= 0)
    return;
  for (int j = 0; j < 299; j++)
    for (long i = 0; i < n; i++)
      g[i * m][j] = g[i * m][j + 1] + 1;
}

void
widened (int m, long n)
{
  if (m <= 0)
    return;
  for (int j = 0; j < 299; j++)
    for (long i = 0; i < n; i++)
      g[i * m][j] = g[i * m][j + 1] + 1;
}

void
nonzero (unsigned int m, unsigned int n)
{
  if (!m)
    return;
  for (int j = 0; j < 299; j++)
    for (unsigned int i = 0; i < n; i++)
      g[i * m][j] = g[i * m][j + 1] + 1;
}

/* The step can be zero in these two.  */

void
nonnegative (long m, long n)
{
  if (m < 0)
    return;
  for (int j = 0; j < 299; j++)
    for (long i = 0; i < n; i++)
      g[i * m][j] = g[i * m][j + 1] + 1;
}

void
unguarded (long m, long n)
{
  for (int j = 0; j < 299; j++)
    for (long i = 0; i < n; i++)
      g[i * m][j] = g[i * m][j + 1] + 1;
}

/* { dg-final { scan-tree-dump-times "applying unroll and jam" 3 "unrolljam" } } */
