/* { dg-do compile } */
/* { dg-options "-O3 -mbig-endian --param aarch64-autovec-preference=asimd-only" } */

/* The elements of an Advanced SIMD vector are the last ones of the SVE
   register, so a predicate for the first 16 bytes doesn't select them.  */

int
any (int *a, int n)
{
  _Bool r = 0;
  for (int i = 0; i < n; i++)
    r |= a[i] > 5;
  return r;
}

int
all (int *a, int n)
{
  _Bool r = 1;
  for (int i = 0; i < n; i++)
    r &= a[i] > 5;
  return r;
}

int
parity (int *a, int n)
{
  _Bool r = 0;
  for (int i = 0; i < n; i++)
    r ^= a[i] > 5;
  return r;
}

/* { dg-final { scan-assembler {\tumaxp\tv} } } */
/* { dg-final { scan-assembler {\tuminp\tv} } } */
/* { dg-final { scan-assembler {\taddv\t} } } */
/* { dg-final { scan-assembler-not {\tptrue\tp[0-9]+\.b, vl16\n} } } */
