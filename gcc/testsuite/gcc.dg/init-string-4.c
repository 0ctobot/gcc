/* A string that follows the last element of a char array initializes the next
   member.  It isn't the value of the whole array, even if a designator skipped
   the first element or if an earlier initializer already set the array.  */
/* { dg-do run } */
/* { dg-options "" } */

struct P { char m[3]; char f[8]; };
struct Q { int k; struct P p; int z; };
struct A { char a[2][3]; char b[4]; };
struct I { int n; int m[2]; char f[8]; };

struct P p1 = { "ab", .m[0] = 'x', 'y', 'z', "string" };
struct P p2 = { "ab", "base", .m[1] = 'y', 'z', "string" };
struct P p3[2] = { [1].m = "ab", [1].m[2] = 'z', "string" };
struct Q q1 = { 1, { "ab", "base" }, 9, .p = 'x', 'y', 'z', "string", 4 };
struct Q q2 = { 1, .p.m[1] = 'y', 'z', "string", 4 };
struct A a1 = { .a[0][1] = 'y', 'z', "st", "str" };
struct I i1 = { 1, .m[1] = 3, "string" };

#define CHECK_M(m, a, b, c) \
  if (m[0] != a || m[1] != b || m[2] != c) \
    __builtin_abort ()
#define CHECK_F(f, str) \
  if (__builtin_strcmp (f, str) != 0) \
    __builtin_abort ()

__attribute__ ((noipa)) void
check_auto (struct P v)
{
  struct Q q = { 1, v, 9, .p = 'x', 'y', 'z', "string", 4 };
  CHECK_M (q.p.m, 'x', 'y', 'z');
  CHECK_F (q.p.f, "string");
  if (q.k != 1 || q.z != 4)
    __builtin_abort ();
}

int
main (void)
{
  CHECK_M (p1.m, 'x', 'y', 'z');
  CHECK_F (p1.f, "string");
  CHECK_M (p2.m, 'a', 'y', 'z');
  CHECK_F (p2.f, "string");
  CHECK_M (p3[1].m, 'a', 'b', 'z');
  CHECK_F (p3[1].f, "string");
  CHECK_M (q1.p.m, 'x', 'y', 'z');
  CHECK_F (q1.p.f, "string");
  CHECK_M (q2.p.m, 0, 'y', 'z');
  CHECK_F (q2.p.f, "string");
  if (q1.k != 1 || q1.z != 4 || q2.k != 1 || q2.z != 4)
    __builtin_abort ();
  CHECK_M (a1.a[0], 0, 'y', 'z');
  CHECK_F (a1.a[1], "st");
  CHECK_F (a1.b, "str");
  if (i1.n != 1 || i1.m[0] != 0 || i1.m[1] != 3)
    __builtin_abort ();
  CHECK_F (i1.f, "string");

  check_auto ((struct P) { "ab", "base" });
  return 0;
}
