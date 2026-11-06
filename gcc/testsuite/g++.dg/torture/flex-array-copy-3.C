/* A copy of a constant object doesn't include the data of a flexible array
   member when the member starts at the end of the object.  The copy must be
   made like any other then.  It isn't possible to copy an array from memory as
   a whole when the data goes past the end of an element, even if the data of
   another element fits.  */
/* { dg-do run { target c++11 } } */
/* { dg-additional-options "-fpermissive -w -fdump-tree-gimple" } */

struct S { int a; int b[]; };
struct P { int a; char c; char b[]; };
struct N { int z; P x[2]; int e; };
struct M { int z; P x; };
struct Q { P x[2]; };

constexpr S s1 = { 1, { 2, 3 } };
constexpr S s2 = { 11, { 12 } };
constexpr P p1 = { 21, 'x', "yz" };
constexpr P p2 = { 22, 'x', "yzabcdefg" };

__attribute__ ((noipa)) void
check (const S *s, int first)
{
  if (s->a != first)
    __builtin_abort ();
}

__attribute__ ((noipa)) void
check (const P *p, int first)
{
  if (p->a != first || p->c != 'x')
    __builtin_abort ();
}

__attribute__ ((noipa)) void
check (const N *n, int first, int last)
{
  if (n->z != first || n->e != last)
    __builtin_abort ();
  check (&n->x[0], 21);
  check (&n->x[1], 22);
}

__attribute__ ((noipa)) void
check_padding (const P *p)
{
  if (p->a != 21 || __builtin_strcmp (&p->c, "xyz"))
    __builtin_abort ();
}

__attribute__ ((noipa)) void
check_variable (int i)
{
  P x[4] = { p1, p2, p1, { i, 'x' } };
  check (&x[0], 21);
  check (&x[1], 22);
  check (&x[2], 21);
  check (&x[3], i);

  /* The data of n.x[1] must not get into n.e.  */
  N n = { i, { p1, p2 }, 0 };
  check (&n, i, 0);
}

inline void *
operator new (__SIZE_TYPE__, void *p) noexcept
{
  return p;
}

/* Initialize an object in place and check the memory behind it.  The object
   isn't constant and must not get data that goes past its end.  */

alignas (int) char buf[64];

__attribute__ ((noipa)) void
check_guard (int size)
{
  for (int i = size; i < sizeof buf; i++)
    if (buf[i] != 0x55)
      __builtin_abort ();
}

__attribute__ ((noipa)) void
check_in_place (int i)
{
  __builtin_memset (buf, 0x55, sizeof buf);
  M *m = new (buf) M { i, p2 };
  check_guard (sizeof (M));
  check (&m->x, 22);
  if (m->z != i)
    __builtin_abort ();

  __builtin_memset (buf, 0x55, sizeof buf);
  Q *q = new (buf) Q { { { i, 'x' }, p2 } };
  check_guard (sizeof (Q));
  check (&q->x[0], i);
  check (&q->x[1], 22);

  __builtin_memset (buf, 0x55, sizeof buf);
  q = new (buf) Q { { p2, { i, 'x' } } };
  check_guard (sizeof (Q));
  check (&q->x[0], 22);
  check (&q->x[1], i);
}

int
main (void)
{
  S one = s1;
  S two[2] = { s1, s2 };
  P p = p1;

  check (&one, 1);
  check (&two[0], 1);
  check (&two[1], 11);
  check_padding (&p);
  check_variable (7);
  check_in_place (7);
}

/* { dg-final { scan-tree-dump "one\\.a = 1;" "gimple" } } */
/* { dg-final { scan-tree-dump "two\\\[1\\\]\\.a = 11;" "gimple" } } */
