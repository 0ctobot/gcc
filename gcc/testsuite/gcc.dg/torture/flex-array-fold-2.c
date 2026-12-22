/* { dg-do run } */
/* { dg-require-effective-target int32 } */
/* { dg-skip-if "link_error has to be optimized away" { *-*-* } { "-O0" } { "" } } */

/* Like flex-array-fold-1.c, but the string is in a union in front of another
   member or in an element of an array.  The other members can be folded, and
   so can a read of several members that ends in front of the string.  */

struct S { int a; char s[]; };
union U { struct S s; char pad[16]; };
struct M { union U u; int z; };
struct E { int a; int b; struct S s; };

static const struct M m = { { .s = { 1, "abc" } }, 2 };
static const union U u[2] = {
  { .s = (struct S) { 1, "abc" } },
  { .pad = "x" }
};
static const struct E e = { 1, 2, { 3, "abcdefgh" } };
static const int b_and_a[2] = { 2, 3 };

extern void link_error (void);

int
main (void)
{
  if (m.z != 2 || m.u.s.a != 1 || u[1].pad[0] != 'x')
    link_error ();

  /* Read e.b and e.s.a at once.  */
  unsigned long long c1, c2;
  __builtin_memcpy (&c1, &e.b, sizeof c1);
  __builtin_memcpy (&c2, b_and_a, sizeof c2);
  if (c1 != c2)
    link_error ();

  if (m.u.s.s[1] != 'b' || m.u.pad[sizeof (int) + 1] != 'b')
    __builtin_abort ();
  if (u[0].s.s[2] != 'c' || u[0].pad[sizeof (int) + 2] != 'c')
    __builtin_abort ();
  if (m.u.pad[sizeof (int) + 5] != 0 || u[0].pad[sizeof (int) + 5] != 0)
    __builtin_abort ();
  return 0;
}
