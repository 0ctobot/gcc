/* { dg-do compile } */
/* { dg-options "-O2 -fno-semantic-interposition -fdump-tree-optimized" } */

/* A hint on a variable that holds the result of a short-circuit test must not
   keep the start of the function from being inlined into the callers after the
   rest got split off.  */

#define likely(x) __builtin_expect (!!(x), 1)
#define unlikely(x) __builtin_expect (!!(x), 0)

struct s { int a, b, c; };

int e1 (struct s *, int);
int e2 (int, int);

int
early_return (struct s *p, int n)
{
  _Bool c = !p->a || !p->b;
  if (likely (c))
    return 0;
  int r = 0;
  for (int i = 0; i < n; i++)
    {
      r += e1 (p, i);
      r ^= e2 (r, i);
      if (r & 1)
	r += e1 (p, r);
      if (r & 4)
	r += e2 (r, p->c);
      r *= 3;
    }
  r += e1 (p, 3);
  r += e2 (r, 4);
  r += e1 (p, 5);
  r += e2 (r, 6);
  return r;
}

int call1 (struct s *p) { return early_return (p, 4) + 1; }
int call2 (struct s *p) { return early_return (p, 5) + 2; }
int call3 (struct s *p) { return early_return (p, 6) + 3; }

int
slow_part (struct s *p, int n)
{
  _Bool c = p->a || p->b;
  if (unlikely (c))
    {
      int r = 0;
      for (int i = 0; i < n; i++)
	{
	  r += e1 (p, i);
	  r ^= e2 (r, i);
	  if (r & 1)
	    r += e1 (p, r);
	  if (r & 4)
	    r += e2 (r, p->c);
	  r *= 3;
	}
      r += e1 (p, 3);
      r += e2 (r, 4);
      r += e1 (p, 5);
      r += e2 (r, 6);
      return r;
    }
  return 0;
}

int call4 (struct s *p) { return slow_part (p, 4) + 1; }
int call5 (struct s *p) { return slow_part (p, 5) + 2; }

/* { dg-final { scan-tree-dump-not {= (early_return|slow_part) \(} "optimized" } } */
