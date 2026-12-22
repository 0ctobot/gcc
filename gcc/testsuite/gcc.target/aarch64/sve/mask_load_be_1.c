/* { dg-do compile } */
/* { dg-options "-O3 -mbig-endian -msve-vector-bits=256" } */

/* The last iteration of the vectorized loops has one active element.  */

void
f (long *restrict a, long *restrict b)
{
  for (int i = 0; i < 5; i++)
    a[i] = b[i] + 1;
}

/* The elements of B are loaded into containers of 32 bits.  */

short
g (short *b, int *a)
{
  short s = 0;
  int n = 0;
  for (int i = 0; i < 20; i++)
    {
      if (a[i])
	n++;
      if (i < 9)
	s += b[i] ^ 5;
    }
  *a = n;
  return s;
}

/* { dg-final { scan-assembler {\tld1d\tz[0-9]+\.d, p[0-7]/z, \[x[0-9]+, #1, mul vl\]} } } */
/* { dg-final { scan-assembler {\tld1h\tz[0-9]+\.s, p[0-7]/z, \[x[0-9]+, #1, mul vl\]} } } */
/* { dg-final { scan-assembler-not {\tldr\t[hd][0-9]} } } */
