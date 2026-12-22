/* Tail merging must not turn calls that pass constants of different types
   into one call, even if the constants have the same value.  */
/* { dg-do run } */

#include <stdarg.h>

long long res;

__attribute__((noipa)) void
set (int wide, ...)
{
  va_list ap;
  va_start (ap, wide);
  res = wide ? va_arg (ap, long long) : va_arg (ap, int);
  va_end (ap);
}

__attribute__((noipa)) void
f1 (int c, int wide)
{
  if (c)
    set (wide, -1);
  else
    set (wide, -1LL);
}

__attribute__((noipa)) void
f2 (int c, int wide)
{
  if (c)
    set (wide, -1LL);
  else
    set (wide, -1);
}

int
main (void)
{
  f1 (1, 0);
  if (res != -1)
    __builtin_abort ();
  res = 0;
  f1 (0, 1);
  if (res != -1)
    __builtin_abort ();
  res = 0;
  f2 (0, 0);
  if (res != -1)
    __builtin_abort ();
  res = 0;
  f2 (1, 1);
  if (res != -1)
    __builtin_abort ();
  return 0;
}
