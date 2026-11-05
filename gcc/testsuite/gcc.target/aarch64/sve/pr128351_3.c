/* PR tree-optimization/128351 */
/* { dg-do compile } */
/* { dg-options "-O3 -msve-vector-bits=scalable -fdump-tree-vect-details" } */

/* Due to the offsets in the bounds, folding the iteration count END - START + 1
   hides that it can only wrap to 0 if END is the largest value of its type.
   The loops are versioned for the assumption that it isn't, so they can use
   partial vectors.  */

#define FIND(NAME, START, END)					\
  unsigned long							\
  NAME (int *a, int x, unsigned long m, unsigned long n)	\
  {								\
    unsigned long i;						\
    for (i = START; i <= END; i++)				\
      if (a[i] == x)						\
	break;							\
    return i;							\
  }

FIND (start_plus_1, m + 1, n)
FIND (start_plus_2, m + 2, n)
FIND (start_minus_1, m - 1, n)
FIND (end_minus_1, m, n - 1)
FIND (end_minus_2, m, n - 2)
FIND (end_plus_1, m, n + 1)
FIND (both_plus, m + 1, n + 2)

/* No guard of the inner loop shows that J isn't larger than N, so the check for
   the assumption has to test the count as well.  */

unsigned long
nested (int *a, int x, unsigned long m, unsigned long n)
{
  unsigned long i, j, sum = 0;
  for (j = 0; j < m; j++)
    {
      for (i = j; i <= n; i++)
	if (a[i] == x)
	  break;
      sum += i;
    }
  return sum;
}

/* { dg-final { scan-tree-dump-times "loop vectorized using variable length vectors" 9 "vect" } } */
