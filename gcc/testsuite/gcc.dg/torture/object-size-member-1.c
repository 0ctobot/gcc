/* { dg-do run } */

/* Two members of a union start at the same address and have different sizes.
   The address of one of them is stored on each branch, along with its size.
   The two stores must not turn into a single one, or the size of the wrong
   member is used for one of the branches.  */

union u { char a[4]; char b[16]; };
union u g;

struct r { char *p; __SIZE_TYPE__ n; };

static struct r
pick (int small)
{
  if (small)
    return (struct r) { g.a, sizeof (g.a) };
  return (struct r) { g.b, sizeof (g.b) };
}

__attribute__((noipa)) void
check_returned (int small)
{
  struct r x = pick (small);
  if (__builtin_dynamic_object_size (x.p, 1) < x.n)
    __builtin_abort ();
}

static inline void
store (char **p, int small)
{
  if (small)
    *p = g.a;
  else
    *p = g.b;
}

__attribute__((noipa)) void
check_stored (int small, __SIZE_TYPE__ n)
{
  char *p;
  store (&p, small);
  if (__builtin_dynamic_object_size (p, 1) < n)
    __builtin_abort ();
}

int
main (void)
{
  check_returned (1);
  check_returned (0);
  check_stored (1, sizeof (g.a));
  check_stored (0, sizeof (g.b));
  return 0;
}
