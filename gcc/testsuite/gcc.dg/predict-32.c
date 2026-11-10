/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-profile_estimate" } */

/* Like predict-27.c, but the hint is on a comparison of the value that the PHI
   node selects, which is what !!x and !x are if x isn't a boolean.  */

#define likely(x) __builtin_expect (!!(x), 1)
#define unlikely(x) __builtin_expect (!!(x), 0)

struct s { int a, b; };

void warn (int);
void fast (struct s *);

void
nonzero (struct s *p)
{
  int err = 0;
  if (p->a || p->b)
    err = -22;
  if (unlikely (err))
    warn (err);
  fast (p);
}

void
negative (struct s *p)
{
  int err = 0;
  if (p->a || p->b)
    err = -22;
  if (unlikely (err < 0))
    warn (err);
  fast (p);
}

void
zero (struct s *p)
{
  int err = 0;
  if (p->a || p->b)
    err = -22;
  if (likely (!err))
    fast (p);
  else
    warn (err);
}

void
null (struct s *p)
{
  struct s *q = p;
  if (p->a || p->b)
    q = 0;
  if (unlikely (!q))
    warn (1);
  fast (p);
}

/* Both constants take the expected branch.  */

void
not_unexpected (struct s *p)
{
  int err = 1;
  if (p->a || p->b)
    err = 2;
  if (unlikely (err < 0))
    warn (err);
  fast (p);
}

/* The two branches that select each constant and the four tests with a hint.  */
/* { dg-final { scan-tree-dump-times "__builtin_expect heuristics of edge \[0-9\]+->\[0-9\]+: 10.00%" 11 "profile_estimate" } } */
/* { dg-final { scan-tree-dump-times "__builtin_expect heuristics of edge \[0-9\]+->\[0-9\]+: 90.00%" 1 "profile_estimate" } } */
