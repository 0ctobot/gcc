/* { dg-do run } */

/* When the loop over J starts, p[1] is a[1].  The same loop may have stored N
   there through P in the previous iteration of the loop over I, so the value
   isn't always the 0 from before that loop.  */

int a[3], h;

__attribute__((noipa)) void
f (void)
{
  for (int n = 0; n < 3; n++)
    {
      a[1] = 0;
      for (int i = 0; i < n; i++)
	{
	  int *p = &a[0];
	  for (int j = i; j < 3; j++)
	    {
	      if (j != i)
		p[0] = n;
	      h ^= p[1];
	      p = &a[1];
	    }
	}
    }
}

int
main (void)
{
  f ();
  if (h != 2)
    __builtin_abort ();
  return 0;
}
