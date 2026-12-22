/* PR tree-optimization/128672 */
/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-optimized" } */

/* The last statement repeats the one in the first branch, and the other branch
   can negate its own result.  As such, each function needs a single division or
   product on every path.  */

int g, h, s;

int
f1 (int a, int p)
{
  int x;
  if (p)
    {
      g = a / -10;
      x = 1;
    }
  else
    {
      g = a / 10;
      x = 2;
    }
  h = a / -10;
  return x;
}

int
f2 (int a, int b, int p)
{
  int x, n = -a;
  s = n;
  if (p)
    {
      g = n / b;
      x = 1;
    }
  else
    {
      g = a / b;
      x = 2;
    }
  h = n / b;
  return x;
}

int
f3 (int a, int p)
{
  int x;
  if (p)
    {
      g = a * -11;
      x = 1;
    }
  else
    {
      g = a * 11;
      x = 2;
    }
  h = a * -11;
  return x;
}

int
f4 (int a, int b, int p)
{
  int x, n = -a;
  s = n;
  if (p)
    {
      g = n * b;
      x = 1;
    }
  else
    {
      g = a * b;
      x = 2;
    }
  h = n * b;
  return x;
}

/* { dg-final { scan-tree-dump-times " / " 2 "optimized" } } */
/* { dg-final { scan-tree-dump-times " \\* " 2 "optimized" } } */
