/* { dg-do compile } */
/* { dg-options "-O2 -ftrivial-auto-var-init=zero -fdump-tree-optimized" } */

/* A function can be inlined into a caller that's built with a different
   -ftrivial-auto-var-init=, whether or not it has locals to initialize.  */

#define NONE __attribute__((optimize ("trivial-auto-var-init=uninitialized")))
#define PATTERN __attribute__((optimize ("trivial-auto-var-init=pattern")))

struct s
{
  char type;
  long cookie;
};

static long
get (struct s *p)
{
  return p->cookie;
}

static void
fill (struct s *p, long cookie)
{
  struct s r;

  r.type = 1;
  r.cookie = cookie;
  *p = r;
}

NONE long
none (struct s *p, struct s *q)
{
  fill (q, 1);
  return get (p);
}

PATTERN long
pattern (struct s *p, struct s *q)
{
  fill (q, 2);
  return get (p);
}

/* { dg-final { scan-tree-dump-not "get" "optimized" } } */
/* { dg-final { scan-tree-dump-not "fill" "optimized" } } */
