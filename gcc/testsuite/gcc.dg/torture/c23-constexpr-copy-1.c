/* { dg-do run } */
/* { dg-options "-std=c23" } */

/* Initializing an automatic variable from a constexpr object must not change
   the object, even if most of its bytes are zero.  Each function copies the
   same value more than once.  */

#define NI __attribute__((noipa))

struct I { long a; char pad[56]; };
struct O { int n; struct I m; };
union U { struct I i; char c[64]; };
struct P { int n; union U u; struct O o; };

constexpr struct O o1 = { 1, { 5 } };
constexpr struct P p1 = { 3, { { 9 } }, { 4, { 8 } } };

NI void
check (const struct I *p, long a)
{
  if (p->a != a)
    __builtin_abort ();
}

NI void
whole_object (void)
{
  struct O x = o1;
  check (&x.m, 5);
  struct O y = p1.o;
  check (&y.m, 8);
}

NI void
member (void)
{
  struct I x = o1.m;
  check (&x, 5);
  struct I y = p1.u.i;
  check (&y, 9);
  auto z = p1.o.m;
  check (&z, 8);
}

NI void
part_of_a_list (void)
{
  struct O x = { .n = 2, .m = o1.m };
  check (&x.m, 5);
  struct I y[3] = { [1] = o1.m };
  check (&y[1], 5);
}

NI void
local_object (void)
{
  constexpr struct O o = { 7, { 6 } };
  struct I x = o.m;
  check (&x, 6);
  struct I y = o.m;
  check (&y, 6);
}

NI const void *
hide (const void *p)
{
  return p;
}

int
main (void)
{
  for (int i = 0; i < 2; i++)
    {
      whole_object ();
      member ();
      part_of_a_list ();
      local_object ();
    }
  check (&((const struct O *) hide (&o1))->m, 5);
  check (&((const struct P *) hide (&p1))->u.i, 9);
  check (&((const struct P *) hide (&p1))->o.m, 8);
  return 0;
}
