/* PR middle-end/129157 */
/* { dg-do run } */

typedef unsigned long long ull;

#define noipa __attribute__ ((noipa))

/* Both operands of each addition and subtraction are divisible by the first
   divisor, but the result wraps.  */

noipa ull
f1 (int c)
{
  return (long long) ((c ? 0ULL - (ull) (c ? -128 : -128) : 0ULL) % 7) % 5ULL;
}

noipa ull
f2 (int c)
{
  return (long long) ((14ULL - (ull) (c ? 21 : 21)) % 7) % 5ULL;
}

noipa ull
f3 (int c)
{
  return (long long) ((14ULL - (ull) (c ? 21 : 21)) / 7) / 5ULL;
}

noipa ull
f4 (int c)
{
  return (long long) (((ull) (c ? -16 : -16) + 18446744073709551552ULL) / 12)
	 / 9ULL;
}

/* A quotient is wrong for a power of two as well.  */

noipa unsigned int
f5 (int c)
{
  return (long long) ((4U - (unsigned int) (c ? 12 : 12)) / 4U) / 4U;
}

/* A remainder isn't.  */

noipa ull
f6 (int c)
{
  return (long long) ((8ULL - (ull) (c ? 24 : 24)) % 8) % 4ULL;
}

int
main (void)
{
  if (f1 (1) != 2 || f1 (0) != 0)
    __builtin_abort ();
  if (f2 (1) != 2)
    __builtin_abort ();
  if (f3 (1) != 527049830677415760ULL)
    __builtin_abort ();
  if (f4 (1) != 170803185867681032ULL)
    __builtin_abort ();
  if (f5 (1) != (__INT_MAX__ * 2U - 6) / 16)
    __builtin_abort ();
  if (f6 (1) != 0)
    __builtin_abort ();
  return 0;
}
