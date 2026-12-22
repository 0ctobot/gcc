/* { dg-do run } */

/* V is only read once it has been set.  Both functions select between two
   constants with it, and the result of that is only used once HAVE is set or
   NONE is clear.  Each call to expect_one() has to get 1, whatever the register
   of V contains in the first pass of the outer loop.  */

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
sink (int x)
{
  asm volatile ("" : : "g" (x));
}

__attribute__((noipa)) void
expect_one (int x)
{
  if (x != 1)
    __builtin_abort ();
}

__attribute__((noipa)) void
f1 (int n, int a, int b)
{
  int v, have = 0;
  while (n--)
    {
      do
	{
	  int y = 1;
	  if (have)
	    {
	      int x = b;
	      y = 0;
	      if (v)
		{
		  y = 1;
		  x = a;
		}
	      sink (x);
	    }
	  expect_one (y);
	}
      while (more ());
      v = next () != 0;
      have = 1;
    }
}

__attribute__((noipa)) void
f2 (int n, int a, int b)
{
  _Bool v;
  int none = 1;
  while (n--)
    {
      do
	{
	  int y;
	  if (none)
	    y = 1;
	  else
	    {
	      int x;
	      if (v)
		{
		  y = 1;
		  x = a;
		}
	      else
		{
		  y = 0;
		  x = b;
		}
	      sink (x);
	    }
	  expect_one (y);
	}
      while (more ());
      v = next () != 0;
      none = 0;
    }
}

/* Call F with X in many of the registers that it has to preserve.  */

__attribute__((noipa)) void
call (void (*f) (int, int, int), long x)
{
  long a = x, b = x, c = x, d = x, e = x, g = x, h = x, i = x;
  asm volatile ("" : "+g" (a), "+g" (b), "+g" (c), "+g" (d));
  asm volatile ("" : "+g" (e), "+g" (g), "+g" (h), "+g" (i));
  f (3, 5, 9);
  asm volatile ("" : : "g" (a), "g" (b), "g" (c), "g" (d));
  asm volatile ("" : : "g" (e), "g" (g), "g" (h), "g" (i));
}

int
main (void)
{
  call (f1, 0x5a5a5a);
  call (f2, 0x5a5a5a);
  return 0;
}
