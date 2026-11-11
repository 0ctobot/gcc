/* { dg-do run } */
/* { dg-additional-options "-fno-strict-aliasing" } */

/* The offset of the member that container_of () subtracts is only known at run
   time, so points-to analysis doesn't know the offset of the result from the
   start of the variable either.  An access at a constant offset from it can
   still be one to any field, including the first one.  */

#include <stddef.h>

struct pair { int *first; int *second; };
struct holder { long id; struct pair pairs[3]; };
struct triple { int *f0; int *f1; int *f2; };

__attribute__((noipa)) int
index_of_member (int id, int other)
{
  int a = 1, b = 2;
  struct pair h = { &a, &b };
  struct holder *p
    = (struct holder *) ((char *) &h - offsetof (struct holder, pairs[id]));
  if (other)
    p = (struct holder *) &h;
  int old = a;
  switch (id)
    {
    case 1: *p->pairs[1].first = 7; break;
    case 2: *p->pairs[2].first = 7; break;
    }
  return a - old;
}

/* The pointer is before S after the constant and the variable offset.  */

__attribute__((noipa)) int
both_offsets (int c, long n)
{
  int x = 1, y = 4;
  struct triple s = { &y, &y, &y };
  char *p = c ? (char *) &s.f0 : (char *) &s.f2;
  p = p - 12 * sizeof (int *) + n * sizeof (int *);
  int **q = (int **) (p + 19 * sizeof (int *));
  int *old = *q;
  s.f1 = &x;
  int *now = *q;
  int before = x;
  *now += 3;
  return x - before + 10 * (old == now);
}

int
main (void)
{
  if (index_of_member (1, 0) != 6
      || index_of_member (2, 0) != 6)
    __builtin_abort ();
  if (both_offsets (1, -6) != 3)
    __builtin_abort ();
  return 0;
}
