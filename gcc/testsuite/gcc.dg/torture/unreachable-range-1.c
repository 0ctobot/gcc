/* { dg-do run } */

/* All uses of v are below the unreachable check, but the check only runs if d
   is true.  The range that it gives v must not become the global range of v,
   since the values that get selected here can then be computed from v when d is
   false, where v can have any value.  */

__attribute__((noipa)) int
select_one (unsigned v, _Bool d)
{
  int r = 1;
  if (d)
    {
      if (v > 1)
	__builtin_unreachable ();
      r = v;
    }
  return r;
}

__attribute__((noipa)) long
select_signed (int v, _Bool d)
{
  long r = 1;
  if (d)
    {
      if (v < 0 || v > 1)
	__builtin_unreachable ();
      r = v;
    }
  return r;
}

__attribute__((noipa)) int
early_return (unsigned v, _Bool d)
{
  if (d)
    return 1;
  if (v > 1)
    __builtin_unreachable ();
  return v;
}

/* These loops can end before they get to the check.  All that remains of them
   is a choice between 1 and v.  */

__attribute__((noipa)) int
loop_end (unsigned v, unsigned n)
{
  int r = 1;
  while (n--)
    {
      if (v > 1)
	__builtin_unreachable ();
      r = v;
    }
  return r;
}

__attribute__((noipa)) int
outer_loop_end (unsigned v, unsigned n, unsigned m)
{
  int r = 1;
  while (m--)
    {
      unsigned k = n;
      do
	{
	  if (v > 1)
	    __builtin_unreachable ();
	  r = v;
	}
      while (--k);
    }
  return r;
}

/* This loop is followed by calls that never return.  */

__attribute__((noipa)) void
last (int r)
{
  if (r != 1)
    __builtin_abort ();
  __builtin_exit (0);
}

__attribute__((noipa)) void
no_return (unsigned v, unsigned n)
{
  int r = 1;
  while (n--)
    {
      if (v > 1)
	__builtin_unreachable ();
      r = v;
    }
  for (;;)
    last (r);
}

/* The definition itself is under a condition.  */

__attribute__((noipa)) int
conditional (unsigned a, unsigned b, int e, _Bool d)
{
  int r = 2;
  if (e)
    {
      unsigned v = e > 1 ? a : b;
      r = 1;
      if (d)
	{
	  if (v > 1)
	    __builtin_unreachable ();
	  r = v;
	}
    }
  return r;
}

int
main (void)
{
  if (select_one (6, 0) != 1 || select_one (0, 1) != 0)
    __builtin_abort ();
  if (select_signed (6, 0) != 1 || select_signed (1, 1) != 1)
    __builtin_abort ();
  if (early_return (6, 1) != 1 || early_return (0, 0) != 0)
    __builtin_abort ();
  if (loop_end (6, 0) != 1 || loop_end (0, 2) != 0)
    __builtin_abort ();
  if (outer_loop_end (6, 1, 0) != 1 || outer_loop_end (0, 2, 2) != 0)
    __builtin_abort ();
  if (conditional (6, 0, 2, 0) != 1 || conditional (6, 0, 1, 1) != 0)
    __builtin_abort ();
  no_return (6, 0);
  __builtin_abort ();
}
