/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-profile_estimate" } */

/* The hints only describe the values from the last iterations, so they don't
   say anything about how often an iteration finds a match.  */

#define likely(x) __builtin_expect (!!(x), 1)

void slow (int);
void fast (int);
void put (int);
int more (int);

int
search (int *p, int *q, int n)
{
  _Bool found;
  int i = 0;
  do
    {
      found = p[i] == 3 && q[i] == 4;
      i++;
    }
  while (!found && i < n);
  if (likely (found))
    fast (i);
  else
    slow (i);
  return i;
}

int
last_value (int *p, int *q)
{
  _Bool ok;
  int i = 0;
  do
    {
      ok = p[i] == 3 && q[i] == 4;
      put (ok);
      i++;
    }
  while (more (i));
  if (likely (ok))
    fast (i);
  else
    slow (i);
  return i;
}

/* Only the two tests after the loops are predicted by a hint.  */
/* { dg-final { scan-tree-dump-times "__builtin_expect heuristics of edge" 2 "profile_estimate" } } */
