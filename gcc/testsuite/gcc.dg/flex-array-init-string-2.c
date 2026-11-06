/* An object has to be big enough for the string that initializes the flexible
   array member of a nested struct at its end, and a string that fits in front
   of the next member has to leave that member alone.  With a string in both
   places, the one at the end counts.  */
/* { dg-do run } */
/* { dg-options "-O2 -std=gnu11" } */

struct S { int a; char s[]; };
struct E { int a; struct S s; };
union U { struct S s; char pad[16]; };
struct M { union U u; int z; };
union X { struct S s; int x[2]; };
struct F { int a; union X x; };
struct P { int a; char b; char s[]; };
struct PM { struct P p; int z; };
struct US { union U u; struct S s; };

struct E e0 = { 1, { 2, "abcdefghijk" } };
int v0 = 10, z0 = 11;
struct E e1 = { 1, (struct S) { 2, "abcdefghijk" } };
int v1 = 12, z1 = 13;
struct F f0 = { 1, { .s = { 2, "abcdefghijk" } } };
int v2 = 14, z2 = 15;
struct M m0 = { { .s = { 1, "abc" } }, 2 };
int v3 = 16, z3 = 17;
struct M m1 = { { .s = (struct S) { 1, "abcdefghijk" } }, 2 };
int v4 = 18, z4 = 19;
struct US us = { { .s = { 1, "abc" } }, { 2, "abcdefghijk" } };
int v5 = 20, z5 = 21;
struct PM p0 = { { 1, 2, "ab" }, 3 };
union U u0[2] = { { .s = (struct S) { 1, "abc" } },
		  { .pad = "0123456789abcde" } };

/* The first access to each object lets the compiler reach the variables after
   it from the same address.  */
__attribute__((noipa)) void
check_neighbors (void)
{
  e0.a++;
  if (v0 != 10 || z0 != 11)
    __builtin_abort ();
  e1.a++;
  if (v1 != 12 || z1 != 13)
    __builtin_abort ();
  f0.a++;
  if (v2 != 14 || z2 != 15)
    __builtin_abort ();
  m0.z++;
  if (v3 != 16 || z3 != 17)
    __builtin_abort ();
  m1.z++;
  if (v4 != 18 || z4 != 19)
    __builtin_abort ();
  us.s.a++;
  if (v5 != 20 || z5 != 21)
    __builtin_abort ();
}

__attribute__((noipa)) __SIZE_TYPE__
size (void)
{
  return __builtin_object_size (e0.s.s, 1);
}

__attribute__((noipa)) __SIZE_TYPE__
size_behind_union (void)
{
  return __builtin_object_size (us.s.s, 0);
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
  check_neighbors ();
  check_string (e0.s.s, "abcdefghijk");
  check_string (e1.s.s, "abcdefghijk");
  check_string (f0.x.s.s, "abcdefghijk");
  check_string (m0.u.s.s, "abc");
  check_string (m1.u.s.s, "abcdefghijk");
  check_string (us.u.s.s, "abc");
  check_string (us.s.s, "abcdefghijk");
  check_string (p0.p.s, "ab");
  check_string (u0[0].s.s, "abc");
  check_string (u0[1].pad, "0123456789abcde");
  if (m0.z != 3 || m1.z != 3 || p0.z != 3)
    __builtin_abort ();

  if (size () < sizeof "abcdefghijk"
      || size_behind_union () < sizeof "abcdefghijk")
    __builtin_abort ();
  return 0;
}
