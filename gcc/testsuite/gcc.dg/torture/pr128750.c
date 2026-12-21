/* PR middle-end/128750 */
/* { dg-do run { target int32 } } */
/* { dg-additional-options "-fwrapv" } */

/* With -fwrapv, abs (a + 2) * 3 isn't abs (a * 3 + 6) when a * 3 + 6 wraps.  */

__attribute__((noipa)) unsigned
f1 (int a)
{
  return (unsigned) __builtin_abs (a + 2) * 3U;
}

__attribute__((noipa)) int
f2 (int a)
{
  return __builtin_abs (a + 2) * 3;
}

__attribute__((noipa)) unsigned long long
f3 (long long a)
{
  return (unsigned long long) __builtin_llabs (a + 2) * 3U;
}

int
main (void)
{
  if (f1 (1431655763) != -1U
      || f2 (1431655763) != -1
      || f3 (6148914691236517203LL) != -1ULL)
    __builtin_abort ();
  return 0;
}
