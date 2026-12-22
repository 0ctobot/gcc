/* { dg-do run } */

/* V is only read once it has been set, so each of the functions below must
   select the constant in the first pass of its outer loop, whatever the
   register of V contains at that point.  */

__attribute__((noipa)) int
next (void)
{
  return 1;
}

__attribute__((noipa)) int
more (void)
{
  static int i;
  return i++ & 1;
}

__attribute__((noipa)) void
expect_one (int x)
{
  if (x != 1)
    __builtin_abort ();
}

__attribute__((noipa)) void
f1 (int n)
{
  int v, have = 0;
  while (n--)
    {
      do
	expect_one (have ? v : 1);
      while (more ());
      v = next () != 0;
      have = 1;
    }
}

__attribute__((noipa)) void
f2 (int n)
{
  int v, none = 1;
  while (n--)
    {
      do
	expect_one (none ? 1 : v);
      while (more ());
      v = next () != 0;
      none = 0;
    }
}

/* The same in a block that isn't executed in every iteration.  */

__attribute__((noipa)) void
f3 (int n)
{
  int v, have = 0;
  while (n--)
    {
      do
	if (next ())
	  expect_one (have ? v : 1);
      while (more ());
      v = next () != 0;
      have = 1;
    }
}

/* Call F with X in many of the registers that it has to preserve.  */

__attribute__((noipa)) void
call (void (*f) (int), long x)
{
  long a = x, b = x, c = x, d = x, e = x, g = x, h = x, i = x;
  asm volatile ("" : "+g" (a), "+g" (b), "+g" (c), "+g" (d));
  asm volatile ("" : "+g" (e), "+g" (g), "+g" (h), "+g" (i));
  f (3);
  asm volatile ("" : : "g" (a), "g" (b), "g" (c), "g" (d));
  asm volatile ("" : : "g" (e), "g" (g), "g" (h), "g" (i));
}

int
main (void)
{
  call (f1, 0x5a5a5a);
  call (f2, 0x5a5a5a);
  call (f3, 0x5a5a5a);
  return 0;
}
