/* { dg-do compile } */
/* { dg-options "-O2 --param builtin-expect-probability=30 -fdump-tree-profile_estimate-details" } */

/* Like predict-35.c, but the probability of the expected value comes from the
   parameter.  */

void slow (void);
int ext (int);

int
rare (int a, int b)
{
  int v = ext (a) || ext (b);
  if (__builtin_expect (v, 0))
    slow ();
  return 0;
}

/* { dg-final { scan-tree-dump-not "__builtin_expect heuristics of edge" "profile_estimate" } } */
