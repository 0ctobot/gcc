/* { dg-do run } */

/* The iterations of the outer loop are estimated while the subscript is being
   analyzed for the innermost loop.  The value that j has after the middle loop
   must not end up in the evolution of the subscript, or else the stores to the
   same element look independent and the loops get interchanged.  */

#define N 256

int a[N], b[N];

__attribute__((noipa)) void
f1 (int *restrict p, unsigned char n)
{
  for (unsigned char i = 0; i < 8; i++)
    for (int j = 0; j < 12; j++)
      for (unsigned k = 0; k < n; k++)
	p[((int) k * 3 + (unsigned) i * 8) + (long) j] = i ^ k;
}

__attribute__((noipa)) void
f2 (int *restrict p, short n, long m)
{
  for (long i = 0; i < n; i++)
    for (unsigned short j = 0; j < 13; j++)
      for (unsigned long k = 0; k < m; k++)
	*(p + ((int) i * 4 + ((unsigned) j + (long) k * 8))) = i * 7 ^ j ^ k;
}

/* The same loops with volatile stores, which stay in order.  */

__attribute__((noipa)) void
g1 (volatile int *p, unsigned char n)
{
  for (unsigned char i = 0; i < 8; i++)
    for (int j = 0; j < 12; j++)
      for (unsigned k = 0; k < n; k++)
	p[((int) k * 3 + (unsigned) i * 8) + (long) j] = i ^ k;
}

__attribute__((noipa)) void
g2 (volatile int *p, short n, long m)
{
  for (long i = 0; i < n; i++)
    for (unsigned short j = 0; j < 13; j++)
      for (unsigned long k = 0; k < m; k++)
	*(p + ((int) i * 4 + ((unsigned) j + (long) k * 8))) = i * 7 ^ j ^ k;
}

int
main (void)
{
  f1 (a, 5);
  g1 (b, 5);
  if (__builtin_memcmp (a, b, sizeof (a)) != 0)
    __builtin_abort ();

  f2 (a, 12, 3);
  g2 (b, 12, 3);
  if (__builtin_memcmp (a, b, sizeof (a)) != 0)
    __builtin_abort ();
  return 0;
}
