/* PR tree-optimization/128351 */
/* { dg-do compile } */
/* { dg-options "-O3 -msve-vector-bits=scalable -fdump-tree-vect-details" } */

/* The condition for entering each of the loops proves that the iteration count
   can't have wrapped to 0, even if folding the count hides that it's the
   difference between the two operands of that condition.  The loops can
   therefore use partial vectors.  */

#define FIND(NAME, START, COND)					\
  unsigned long							\
  NAME (int *a, int x, unsigned long m, unsigned long n)	\
  {								\
    unsigned long i;						\
    for (i = START; COND; i++)					\
      if (a[i] == x)						\
	break;							\
    return i;							\
  }

FIND (start_plus_1, m + 1, i < n)
FIND (start_plus_2, m + 2, i < n)
FIND (start_plus_4, m + 4, i < n)
FIND (start_minus_1, m - 1, i < n)
FIND (not_equal, m + 1, i != n)
FIND (end_minus_1, m, i < n - 1)
FIND (end_sum, m, i < m + n)

int *
pointer (int *p, int *end, int x)
{
  for (p++; p < end; p++)
    if (*p == x)
      break;
  return p;
}

unsigned long
combined (int *a, int x, unsigned long m, unsigned long n)
{
  unsigned long i;
  if (m > n || n == -1UL)
    return 0;
  for (i = m; i <= n; i++)
    if (a[i] == x)
      break;
  return i;
}

/* The two guards are merged into m < MIN (n, k).  */

unsigned long
merged (int *a, int x, unsigned long m, unsigned long n, unsigned long k)
{
  unsigned long i = m;
  if (m >= n || m >= k)
    return 0;
  do
    if (a[i] == x)
      break;
  while (++i != n);
  return i;
}

/* { dg-final { scan-tree-dump-times "loop vectorized using variable length vectors" 10 "vect" } } */
