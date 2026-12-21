/* PR tree-optimization/129056 */
/* { dg-do compile } */
/* { dg-options "-O2 -fno-tree-vectorize -fno-tree-loop-distribute-patterns -fpredictive-commoning -fdump-tree-pcom-details" } */

/* f1 with hi == lo + 1 stores to p[lo] and p[lo + 2].  Moving the store to
   p[i + 2] out of the loop would make f1 store to p[lo + 1] as well, which is a
   data race.  */

void
f1 (unsigned *p, unsigned x, unsigned y, unsigned long lo, unsigned long hi)
{
  for (unsigned long i = lo; i < hi; i++)
    {
      p[i] = x + i;
      p[i + 2] = y ^ i;
    }
}

/* This loop is known to store to every element up to p[101].  */

void
f2 (unsigned *p, unsigned x, unsigned y)
{
  for (unsigned long i = 0; i < 100; i++)
    {
      p[i] = x + i;
      p[i + 2] = y ^ i;
    }
}

/* The stores of this loop are adjacent, so it stores to every element from p[lo]
   on, no matter how often it iterates.  */

void
f3 (unsigned *p, unsigned x, unsigned y, unsigned long lo, unsigned long hi)
{
  for (unsigned long i = lo; i < hi; i++)
    {
      p[i] = x + i;
      p[i + 1] = y ^ i;
    }
}

/* No other thread can access the array of this function.  */

unsigned
f4 (unsigned x, unsigned y, unsigned long hi)
{
  unsigned a[100], sum = 0;
  for (unsigned long i = 0; i < 100; i++)
    a[i] = i ^ y;
  for (unsigned long i = 0; i < hi; i++)
    {
      a[i] = x + i;
      a[i + 2] = y ^ i;
    }
  for (unsigned long i = 0; i < 100; i++)
    sum = sum * 3 + a[i];
  return sum;
}

/* { dg-final { scan-tree-dump-times "Store-stores chain" 3 "pcom" } } */
