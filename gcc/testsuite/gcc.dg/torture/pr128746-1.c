/* { dg-do run } */

/* P is A in the first iteration, so p[1] = b changes a[1], which is what the
   second iteration reads as p[0].  The value isn't the 0 from in front of the
   loop anymore.  */

int a[2];

__attribute__((noipa)) int
f (int b, int n, int c)
{
  int *p = a;
  int x = 0;
  a[1] = 0;
  for (int i = 0; i < n; i++)
    {
      if (c)
	p[1] = b;
      x += p[0];
      p = &a[1];
    }
  return x;
}

int
main (void)
{
  if (f (5, 2, 1) != 5)
    __builtin_abort ();
  return 0;
}
