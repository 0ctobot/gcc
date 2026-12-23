/* { dg-do run } */

/* When P changes from C to &c[1], p[0] is what p[1] was before.  The loop
   may have stored B there, so the value isn't always the one from in front of
   the loop.  */

short c[8], t;
int a;
long h;

__attribute__((noipa)) long
f (int b, int n)
{
  short *p = c;
  h = p[1];
  for (int i = 0; i < n; i++)
    {
      if (a != -7)
	p[1] = b;
      h = p[0];
      if (n * b != 0)
	p = &c[1];
    }
  *p = t;
  return h;
}

int
main (void)
{
  f (0, 1);
  f (1, 2);
  if (f (2, 3) != 2)
    __builtin_abort ();
  return 0;
}
