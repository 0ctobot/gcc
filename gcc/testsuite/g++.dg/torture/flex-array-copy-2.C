/* A static object can get the data of a flexible array member from a copy of a
   constant object, also when the copy is in a member or in an array.  The data
   counts for the size of the static object, and a read of it isn't zero.  */
/* { dg-do run { target c++11 } } */
/* { dg-additional-options "-fpermissive -w" } */
/* { dg-additional-options "-fsection-anchors" { target section_anchors } } */

struct C { int a; char b[]; };
struct N { long y; C x; };
struct E { short s[]; };
struct M { int a; E e; };

constexpr C c1 = { 5, "abcdefghijk" };
constexpr C c2 = { 6, "lmnopqrstuvwxyz" };
constexpr E e1 = { { 1, 2, 3, 4, 5 } };

static const N n1 = { 1, c1 };
static const N n2 = { 2, c2 };
static const C a1[1] = { c2 };
static const M m1 = { 7, e1 };
static const N n3 = { 3, c1 };
static N v1 = { 4, c1 };
static M v2 = { 8, e1 };
static C v3[1] = { c1 };
static N v4 = { 5, c2 };

__attribute__ ((noipa)) void
check_string (const N *n, long y, const C *c)
{
  if (n->y != y || n->x.a != c->a || __builtin_strcmp (n->x.b, c->b))
    __builtin_abort ();
}

__attribute__ ((noipa)) void
check_array (const C *a, const C *c)
{
  if (a->a != c->a || __builtin_strcmp (a->b, c->b))
    __builtin_abort ();
}

__attribute__ ((noipa)) void
check_shorts (const M *m, int a)
{
  if (m->a != a)
    __builtin_abort ();
  for (int i = 0; i < 5; i++)
    if (m->e.s[i] != i + 1)
      __builtin_abort ();
}

__attribute__ ((noipa)) char
get_char (void)
{
  return ((const char *) &n2)[__builtin_offsetof (N, x.b) + 3];
}

/* These two are past the end of the array element.  */
__attribute__ ((noipa)) char
get_array_char (void)
{
  return a1[0].b[7];
}

__attribute__ ((noipa)) long
get_array_long (void)
{
  long l;
  __builtin_memcpy (&l, (const char *) a1 + 8, sizeof l);
  return l;
}

int
main (void)
{
  check_string (&n1, 1, &c1);
  check_string (&n2, 2, &c2);
  check_string (&n3, 3, &c1);
  check_string (&v1, 4, &c1);
  check_string (&v4, 5, &c2);
  check_array (a1, &c2);
  check_array (v3, &c1);
  check_shorts (&m1, 7);
  check_shorts (&v2, 8);
  if (get_char () != 'o' || get_array_char () != 's')
    __builtin_abort ();
  long l;
  __builtin_memcpy (&l, c2.b + 8 - __builtin_offsetof (C, b), sizeof l);
  if (get_array_long () != l)
    __builtin_abort ();
}
