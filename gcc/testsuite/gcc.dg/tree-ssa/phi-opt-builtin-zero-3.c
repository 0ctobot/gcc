/* { dg-do compile } */
/* { dg-options "-O2" } */

/* The vectorizer turns the four calls into one that counts the bits of each
   element of a vector.  phiopt only knows the value for zero of a scalar call
   and crashed here.  */

void
f (unsigned *restrict a, int *restrict o, int c)
{
  unsigned a0 = a[0]++, a1 = a[1]++, a2 = a[2]++, a3 = a[3]++;
  int r0 = 0, r1 = 0, r2 = 0, r3 = 0;
  if (c)
    {
      r0 = __builtin_popcount (a0);
      r1 = __builtin_popcount (a1);
      r2 = __builtin_popcount (a2);
      r3 = __builtin_popcount (a3);
    }
  o[0] = r0;
  o[1] = r1;
  o[2] = r2;
  o[3] = r3;
}
