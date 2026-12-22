/* { dg-do run } */

/* The unreachable check is in an endless loop that can also be entered in the
   middle.  The first iteration gets around the check and ends the program.  */

__attribute__((noipa)) void
last (int r)
{
  if (r != 1)
    __builtin_abort ();
  __builtin_exit (0);
}

__attribute__((noipa)) void
two_entries (unsigned v, _Bool d, _Bool middle)
{
  int r = 1;

  if (middle)
    goto in;
  for (;;)
    {
      r = 1;
      if (d)
	{
	  if (v > 1)
	    __builtin_unreachable ();
	  r = v;
	}
    in:
      last (r);
    }
}

int
main (void)
{
  two_entries (6, 0, 0);
  __builtin_abort ();
}
