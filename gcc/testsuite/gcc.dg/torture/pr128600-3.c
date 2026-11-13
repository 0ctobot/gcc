/* PR tree-optimization/128600 */
/* { dg-do run } */
/* { dg-require-effective-target int32plus } */

/* All values fit in int, but the change of x + y or x - y from one iteration
   to the next doesn't.  Folding the steps of x and y must not give a constant
   that hides this.  */

#define MIN (-0x7fffffff - 1)

int g;

/* The second coefficients of the steps add up to a multiple of 2^32.  */

__attribute__((noipa)) void
f1 (int n)
{
  int x = -0x40000000 + 3, y = -0x40000000 + 4;
  int s = 0x3fffffff, t = 0x3ffffffe;
  for (int i = 0; i < n; i++)
    {
      g = x + y;
      x += s;
      y += t;
      s = (int) ((unsigned int) s + 0x80000000);
      t = (int) ((unsigned int) t + 0x80000000);
    }
}

/* The steps are converted from an unsigned type.  */

__attribute__((noipa)) void
f2 (int n)
{
  int x = -0x40000000 + 3, y = 0x40000000 - 4;
  unsigned int s = 0x3fffffff, t = -0x3ffffffe;
  for (int i = 0; i < n; i++)
    {
      g = x - y;
      x += (int) s;
      y += (int) t;
      s += 0x80000000;
      t += 0x80000000;
    }
}

/* Only the first coefficients overflow.  */

__attribute__((noipa)) void
f3 (int n)
{
  int x = 0x3fffffff, y = 0x3fffffff;
  unsigned int s = -0x40000004u, t = -0x40000004u;
  for (int i = 0; ; i++)
    {
      g = x + y;
      if (i == n - 1)
	break;
      x += (int) s;
      y += (int) t;
      s += 0x40000000;
      t -= 0x40000000;
    }
}

__attribute__((noipa)) void
f4 (int n)
{
  int x = 0x3fffffff, y = -0x3fffffff;
  unsigned int s = -0x40000004u, t = 0x40000004;
  for (int i = 0; ; i++)
    {
      g = x - y;
      if (i == n - 1)
	break;
      x += (int) s;
      y += (int) t;
      s += 0x40000000;
      t += 0x40000000;
    }
}

/* No coefficient overflows, but the unsigned step of x wraps to a negative
   value in the third iteration.  */

__attribute__((noipa)) void
f5 (int n)
{
  int x = MIN, y = 5;
  unsigned int s = 0x7ffffffe, t = -5u;
  for (int i = 0; ; i++)
    {
      g = x + y;
      if (i == n - 1)
	break;
      x += (int) s;
      y += (int) t;
      s++;
      t--;
    }
}

__attribute__((noipa)) void
f6 (int n)
{
  int x = MIN, y = -5;
  unsigned int s = 0x7ffffffe, t = 5;
  for (int i = 0; ; i++)
    {
      g = x - y;
      if (i == n - 1)
	break;
      x += (int) s;
      y += (int) t;
      s++;
      t++;
    }
}

int
main (void)
{
  f1 (3);
  if (g != -0x7fffffff)
    __builtin_abort ();
  f2 (3);
  if (g != -0x7fffffff)
    __builtin_abort ();
  f3 (2);
  if (g != -10)
    __builtin_abort ();
  f4 (2);
  if (g != -10)
    __builtin_abort ();
  f5 (4);
  if (g != -16)
    __builtin_abort ();
  f6 (4);
  if (g != -16)
    __builtin_abort ();
  return 0;
}
