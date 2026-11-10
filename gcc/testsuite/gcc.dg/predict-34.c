/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-ethread-details -fdump-tree-profile_estimate-details" } */

/* A __builtin_expect () hint on a PHI node only keeps the PHI node from being
   threaded early if the hint is used on the branches that pick the PHI node's
   constants.  */

#define unlikely(x) __builtin_expect (!!(x), 0)

void slow (void);
int ext (int);

/* The hint describes both calls.  */

int
used (int a, int b)
{
  int v = ext (a) || ext (b);
  if (unlikely (v))
    slow ();
  return 0;
}

/* The hint limits the probability of the second call's result.  */

int
used_too (int a, int b)
{
  int v = ext (a) && ext (b);
  if (unlikely (v))
    slow ();
  return 0;
}

/* The hint isn't reached if the call returns nonzero, so it says nothing about
   the call.  */

int
unused (int x, int a)
{
  int v = 0;
  if (x < 0)
    {
      if (ext (a))
	return -1;
      v = 1;
    }
  if (unlikely (v))
    slow ();
  return 0;
}

/* { dg-final { scan-tree-dump-not "Function used.*Registering jump thread.*Function unused" "ethread" } } */
/* { dg-final { scan-tree-dump "Function unused.*Registering jump thread" "ethread" } } */
/* { dg-final { scan-tree-dump-times "__builtin_expect heuristics of edge" 4 "profile_estimate" } } */
/* { dg-final { scan-tree-dump-times "Lowered guessed probability" 1 "profile_estimate" } } */
