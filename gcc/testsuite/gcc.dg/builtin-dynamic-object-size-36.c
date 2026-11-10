/* { dg-do run } */
/* { dg-options "-O2" } */

/* The addresses of two members at the same offset mustn't replace each other
   before the object sizes have been computed, since the members' sizes differ.
   This also holds for a selection between more than two pointers, for a value
   loaded from a location that another store may have changed, and for pointers
   computed from the two addresses with the same offset.  */

typedef __SIZE_TYPE__ size_t;

struct addr
{
  int family;
  union
  {
    char v4[4];
    char v6[16];
  };
};

struct box
{
  char *p;
};

struct addr g;
char other[32];
char *sink;
int count;

__attribute__ ((noipa)) void
use (char *p)
{
  sink = p;
}

__attribute__ ((noipa)) size_t
select_addr (int family)
{
  char *p;

  if (family == 2)
    p = g.v4;
  else if (family == 10)
    p = g.v6;
  else
    p = other;
  return __builtin_dynamic_object_size (p, 1);
}

/* O can point to B->p.  */

__attribute__ ((noipa)) size_t
store (struct box *b, char **o)
{
  b->p = g.v4;
  *o = g.v6;
  return __builtin_dynamic_object_size (b->p, 1);
}

/* Too large for the early inliner, so that the size is computed after value
   numbering has seen both pointers of offset ().  */

static size_t
size (char *p, int n)
{
  size_t s = __builtin_dynamic_object_size (p, 1);

  for (int i = 0; i < n; i++)
    {
      count += i;
      if (count & 8)
	count ^= n;
      use (sink);
      if (count == 77)
	use (p);
    }
  return s;
}

__attribute__ ((noipa)) size_t
offset (size_t off, int n)
{
  use (g.v4 + off);
  return size (g.v6 + off, n);
}

int
main (void)
{
  struct box b;

  if (select_addr (2) != 4 || select_addr (10) != 16
      || select_addr (0) != sizeof (other))
    __builtin_abort ();
  if (store (&b, &b.p) < 16)
    __builtin_abort ();
  if (offset (2, 3) < 14)
    __builtin_abort ();
  return 0;
}
