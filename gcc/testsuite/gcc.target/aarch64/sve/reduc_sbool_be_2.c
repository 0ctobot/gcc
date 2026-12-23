/* { dg-do compile } */
/* { dg-options "-O3 -mbig-endian --param aarch64-autovec-preference=sve-only" } */

int
parity (int *a, int n)
{
  _Bool r = 0;
  for (int i = 0; i < n; i++)
    r ^= a[i] > 5;
  return r;
}

/* { dg-final { scan-assembler {\tcntp\tx[0-9]+, p[0-7], p[0-9]+\.s\n} } } */
