/* { dg-do compile } */
/* { dg-options "-O3 -mbig-endian --param aarch64-autovec-preference=asimd-only" } */

/* The elements of an Advanced SIMD vector are the last ones of the SVE
   register, so a predicate for the first 16 bytes doesn't select them.  */

int
find (int *a, int n, int x)
{
  for (int i = 0; i < n; i++)
    if (a[i] > x)
      return i;
  return -1;
}

/* { dg-final { scan-assembler {\tumaxp\tv} } } */
/* { dg-final { scan-assembler-not {\tptrue\tp[0-9]+\.[bhsd], vl(4|16)\n} } } */
