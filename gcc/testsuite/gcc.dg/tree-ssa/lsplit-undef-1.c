/* { dg-do compile } */
/* { dg-options "-O2 -fsplit-loops -fdump-tree-lsplit-details" } */

/* V may have no value, but every iteration of the loop reads it.  The loop can
   still be split.  */

extern void lower (int), upper (int);

void
f (int *q, int a, int n)
{
  int v;
  if (a)
    v = q[a] & 63;
  for (int i = 0; i < n; i++)
    {
      if (i < v)
	lower (i);
      else
	upper (i);
    }
}

/* { dg-final { scan-tree-dump-times ";; Loop split" 1 "lsplit" } } */
