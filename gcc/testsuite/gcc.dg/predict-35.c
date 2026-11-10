/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-profile_estimate-details" } */

/* A constant that contradicts a __builtin_expect_with_probability () hint is
   only unlikely if the expected value has a probability above one half.  With
   a lower one, the branches that pick the constant must not get the hint's
   probability.  */

void slow (void);
int ext (int);

int
rare (int a, int b)
{
  int v = ext (a) || ext (b);
  if (__builtin_expect_with_probability (v, 1, 0.01))
    slow ();
  return 0;
}

int
often (int a, int b)
{
  int v = ext (a) || ext (b);
  if (__builtin_expect_with_probability (v, 0, 0.2))
    slow ();
  return 0;
}

int
half (int a, int b)
{
  int v = ext (a) || ext (b);
  if (__builtin_expect_with_probability (v, 0, 0.5))
    slow ();
  return 0;
}

/* Only the conditions with the hints themselves.  */
/* { dg-final { scan-tree-dump-times "__builtin_expect_with_probability heuristics of edge" 3 "profile_estimate" } } */
