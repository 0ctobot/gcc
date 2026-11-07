/* If the step of a loop is only known at run time and turns out to be zero, all
   of its iterations update the same element.  Unroll-and-jam and loop
   interchange would then change the order of these updates.  */
/* { dg-do run } */

/* Unroll-and-jam, with a step in the inner loop.  */

__attribute__ ((noipa)) void
jam_inner (unsigned *restrict a, unsigned *restrict b, long n)
{
  for (int i = 0; i < 40; i++)
    for (int j = 0; j < 40; j++)
      a[n * j] = a[n * j] * 3 + b[i];
}

/* Unroll-and-jam, with a step in each loop.  */

__attribute__ ((noipa)) void
jam_both (unsigned (*restrict a)[64], int *restrict s, long m, long n)
{
  for (long i = 0; i < 8; i++)
    for (long j = 0; j < 40; j++)
      {
	a[m * i][n * j] = a[m * i][n * j] * 3 + i - j;
	s[j] += i;
      }
}

/* Loop interchange, since the inner loop walks down the columns.  */

__attribute__ ((noipa)) void
interchange (unsigned char (*restrict a)[64],
	     unsigned char (*restrict b)[64], unsigned long n)
{
  for (unsigned long i = 0; i < 61; i++)
    for (unsigned long j = 0; j < 59; j++)
      a[n * j][n * i] = a[n * j][n * i] * 3 + b[j][i] + i;
}

static unsigned a1[1], a2[1][64], b1[40];
static int s[40];
static unsigned char a3[1][64], b3[64][64];

int
main (void)
{
  unsigned expected = 0;
  for (int i = 0; i < 40; i++)
    b1[i] = i * i;
  for (int i = 0; i < 40; i++)
    for (int j = 0; j < 40; j++)
      expected = expected * 3 + b1[i];
  jam_inner (a1, b1, 0);
  if (a1[0] != expected)
    __builtin_abort ();

  expected = 0;
  for (int i = 0; i < 8; i++)
    for (int j = 0; j < 40; j++)
      expected = expected * 3 + i - j;
  jam_both (a2, s, 0, 0);
  if (a2[0][0] != expected)
    __builtin_abort ();

  unsigned char expected3 = 0;
  for (int i = 0; i < 64; i++)
    for (int j = 0; j < 64; j++)
      b3[i][j] = i * 31 ^ j * 11;
  for (int i = 0; i < 61; i++)
    for (int j = 0; j < 59; j++)
      expected3 = expected3 * 3 + b3[j][i] + i;
  interchange (a3, b3, 0);
  if (a3[0][0] != expected3)
    __builtin_abort ();
  return 0;
}
