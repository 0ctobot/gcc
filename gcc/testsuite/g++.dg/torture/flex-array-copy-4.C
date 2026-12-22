/* A const automatic object that GCC makes static and the temporary that a
   static reference refers to can hold data for a flexible array member as well.
   The size of each has to include the data, or the variables behind it are read
   at the wrong address.  */
/* { dg-do run { target c++11 } } */
/* { dg-additional-options "-fpermissive -w" } */
/* { dg-additional-options "-fsection-anchors" { target section_anchors } } */

#include <initializer_list>

struct C { int a; char b[]; };
struct N { long y[4]; C x; };
struct S { long y[4]; long s[]; };

constexpr C c1 = { 5, "abcdefghijklmnopqrstu" };
constexpr C c2 = { 6, "lmnopqrstuvwxyz01234567890123456789" };
constexpr S s1 = { { 1, 2, 3, 4 }, { 101, 102, 103 } };
constexpr S s2 = { { 11, 12, 13, 14 }, { 101, 102, 103, 104, 105 } };

static N &&r1 = N { { 1, 2, 3, 4 }, c1 };
static N &&r2 = N { { 11, 12, 13, 14 }, c2 };
static N &&r3 = N { { 21, 22, 23, 24 }, c1 };
static S &&r4 = S (s1);
static S &&r5 = S (s2);
static S &&r6 = S (s1);
static std::initializer_list<N> l1 = { { { 31, 32, 33, 34 }, c1 } };
static std::initializer_list<N> l2 = { { { 41, 42, 43, 44 }, c2 } };
static std::initializer_list<N> l3 = { { { 51, 52, 53, 54 }, c1 } };

template <typename T> __attribute__ ((noipa)) void
check (const T &t, long first)
{
  for (int i = 0; i < 4; i++)
    if (t.y[i] != first + i)
      __builtin_abort ();
}

__attribute__ ((noipa)) void
check_list (std::initializer_list<N> l, long first)
{
  check (*l.begin (), first);
}

__attribute__ ((noipa)) void
f1 (void)
{
  check_list ({ { { 1, 2, 3, 4 }, c1 } }, 1);
}

__attribute__ ((noipa)) void
f2 (void)
{
  check_list ({ { { 11, 12, 13, 14 }, c2 } }, 11);
}

__attribute__ ((noipa)) void
f3 (void)
{
  check_list ({ { { 21, 22, 23, 24 }, c1 } }, 21);
}

int
main (void)
{
  f1 ();
  f2 ();
  f3 ();
  check (r1, 1);
  check (r2, 11);
  check (r3, 21);
  check (r4, 1);
  check (r5, 11);
  check (r6, 1);
  check (*l1.begin (), 31);
  check (*l2.begin (), 41);
  check (*l3.begin (), 51);
}
