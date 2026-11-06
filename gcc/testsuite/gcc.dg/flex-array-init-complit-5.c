/* A copy of a const object with a string for the flexible array member of a
   nested struct doesn't include the part of the string that's past the end of
   the copy, and keeps a string that fits in a union with a bigger member.  */
/* { dg-do run } */
/* { dg-options "-O2 -std=gnu11" } */

struct S { int a; char s[]; };
struct E { int a; struct S s; };
union U { struct S s; char pad[16]; };
struct M { union U u; int z; };

static const struct E ce = { 1, { 2, "abcdefghijk" } };
static const union U cu = { .s = { 1, "abc" } };
static const struct M cm = { { .s = { 1, "abc" } }, 2 };
struct T { struct E e; int g[4]; };
struct T t0 = { { 0 }, { 5, 6, 7, 8 } };
struct T t1 = { ce, { 5, 6, 7, 8 } };
struct Q { struct S s; int z; };
struct Q q0 = { cm.u.s, 5 };
struct M m2, m3 = { cu, 2 }, m4 = { cm.u, 3 };
union U u1;

__attribute__((noipa)) void
copy (struct E *e, struct M *m, union U *u)
{
  *e = ce;
  *m = cm;
  *u = cu;
}

__attribute__((noipa)) void
check_string (const char *s, const char *t)
{
  if (__builtin_strcmp (s, t) != 0)
    __builtin_abort ();
}

int
main (void)
{
  copy (&t0.e, &m2, &u1);
  if (t0.e.s.a != 2 || t0.g[0] != 5 || t0.g[1] != 6 || t0.g[2] != 7)
    __builtin_abort ();
  if (t1.e.s.a != 2 || t1.g[0] != 5 || t1.g[1] != 6 || t1.g[2] != 7)
    __builtin_abort ();
  check_string (m2.u.s.s, "abc");
  check_string (m3.u.s.s, "abc");
  check_string (u1.s.s, "abc");
  check_string (m4.u.s.s, "abc");
  if (m2.z != 2 || m3.z != 2 || m4.z != 3 || q0.s.a != 1 || q0.z != 5)
    __builtin_abort ();
  return 0;
}
