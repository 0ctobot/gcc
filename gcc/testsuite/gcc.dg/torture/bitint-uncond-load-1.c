/* { dg-do run { target bitint } } */
/* { dg-options "-std=gnu23" } */

/* The bits above the precision of a _BitInt aren't part of its value, and most
   targets mask them off after each load.  If GCC makes such a load
   unconditional, a read of the same bytes with another type still has to return
   all bits.  */

union U5 { unsigned _BitInt(5) b; unsigned char i; } u5;
union U61 { unsigned _BitInt(61) b; unsigned long long i; } u61;

unsigned long long sums[16];

__attribute__((noipa)) unsigned char
sum_u5 (const int *set, int n)
{
  unsigned long long sum = 0;
  for (int i = 0; i < n; i++)
    {
      if (set[i])
	sum += u5.b;
      sums[i] = sum;
    }
  return u5.i;
}

__attribute__((noipa)) unsigned long long
sum_u61 (const int *set, int n)
{
  unsigned long long sum = 0;
  for (int i = 0; i < n; i++)
    {
      if (set[i])
	sum += u61.b;
      sums[i] = sum;
    }
  return u61.i;
}

int
main (void)
{
  static int set[16];

  u5.i = 0xf3;
  if (sum_u5 (set, 16) != 0xf3 || sums[15] != 0)
    __builtin_abort ();
  u61.i = 0xf123456789abcdef;
  if (sum_u61 (set, 16) != 0xf123456789abcdef || sums[15] != 0)
    __builtin_abort ();

  set[3] = set[8] = 1;
  u5.b = 0x13;
  sum_u5 (set, 16);
  if (sums[2] != 0 || sums[15] != 2 * 0x13)
    __builtin_abort ();
  u61.b = 0x1123456789abcdef;
  sum_u61 (set, 16);
  if (sums[2] != 0 || sums[15] != 2 * 0x1123456789abcdef)
    __builtin_abort ();
  return 0;
}
