/* PR tree-optimization/128600 */
/* { dg-do run } */
/* { dg-require-effective-target int32plus } */

/* All values fit in int, but the change of the step from one iteration to the
   next doesn't.  Multiplying a polynomial by a constant, or negating it, must
   not lose the overflow when the wrapped coefficient is zero.  */

int g;
char c[2];

__attribute__((noipa)) void
f1 (int n)
{
  for (int i = 0; i < n; i++)
    g = (2 * i * i - 1) * 0x40000000;
}

__attribute__((noipa)) void
f2 (int n)
{
  for (int i = 0; i < n; i++)
    g = (i * 131072 - 58322) * (i * 2048 + 1019) * 8;
}

/* The first value is zero.  */

__attribute__((noipa)) void
f3 (int n)
{
  for (int i = 0; i < n; i++)
    g = (3 * i - 2 * i * i) * 0x40000000;
}

__attribute__((noipa)) void
f4 (int n)
{
  for (int i = 0; i < n; i++)
    g = 5 - (2 * i * i - 1) * 0x40000000;
}

/* Only the negation overflows.  */

__attribute__((noipa)) void
f5 (int n)
{
  for (int i = 0; i < n; i++)
    {
      int x = -1 - i * i * -0x40000000;
      int y = -7 - i * i * -0x40000000;
      g = x + y;
    }
}

/* The step is converted from an unsigned type.  */

__attribute__((noipa)) void
f6 (int n)
{
  int x = -1;
  unsigned int y = 0x40000000;
  for (int i = 0; i < n; i++)
    {
      g = x * 2;
      x += (int) y;
      y += 0x80000000;
    }
}

/* The initial value of one factor is only known at run time.  The subscripts
   are 0 and 1.  */

__attribute__((noipa)) void
f7 (char *p, int n, int m)
{
  for (int i = 0; i < n; i++)
    p[(i * 65536 + m) * (i * 32768 + 32767)
      - i * 3221159935LL + 1073709056] = 1;
}

int
main (void)
{
  f1 (2);
  if (g != 1073741824)
    __builtin_abort ();
  f2 (2);
  if (g != 1784994000)
    __builtin_abort ();
  f3 (2);
  if (g != 1073741824)
    __builtin_abort ();
  f3 (3);
  if (g != -2147483647 - 1)
    __builtin_abort ();
  f4 (2);
  if (g != -1073741819)
    __builtin_abort ();
  f5 (2);
  if (g != 2147483640)
    __builtin_abort ();
  f6 (2);
  if (g != 2147483646)
    __builtin_abort ();
  f7 (c, 2, -32768);
  if (c[0] != 1 || c[1] != 1)
    __builtin_abort ();
  return 0;
}
