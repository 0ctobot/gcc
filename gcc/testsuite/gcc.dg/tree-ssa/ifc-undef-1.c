/* { dg-do compile } */
/* { dg-options "-O3 -fdump-tree-ifcvt-details" } */

/* VAL is undefined until there's a match, and it's zero or one afterwards.  The
   other value that the loop selects isn't known to be one, so nothing makes
   use of the undefined value after the loop is converted.  */

int
last_match (int *c, int n)
{
  int val;
  _Bool found = 0;
  for (int i = 0; i < n; i++)
    if (c[i] > 9)
      {
	val = c[i] & 1;
	found = 1;
      }
  return found ? val : -1;
}

/* { dg-final { scan-tree-dump "Applying if-conversion" "ifcvt" } } */
