/* A const object that's initialized with a copy of another one is read from
   memory or folded.  Its initializer must not be stored piece by piece into a
   temporary or another object when it holds data for a flexible array member,
   since that member has no size.  */
/* { dg-do run } */
/* { dg-require-effective-target int32 } */
/* { dg-additional-options "-std=gnu23" } */

#ifdef ONLY_FLEX
struct S { struct { } e; char s[]; };
#define HELLO { { }, "hello" }
#else
struct S { char c; char s[]; };
#define HELLO { 'h', "ello" }
#endif
union U { struct S f; char raw[8]; };
union V { short b[]; char raw[8]; int i; };
struct L { int z; char s[]; };
union X { struct L f; char raw[8]; int i[2]; };
struct N { int z; union U u; int y; };

static const union U u1 = { .f = HELLO };
static const union U u2 = u1;
static const union U u3 = u2;
static const struct N n1 = { 1, u2, 2 };
static const struct N n2 = { .u = u3, .y = 2, .z = 1 };
static const union V v1 = { .b = { 1, 2, 3 } };
static const union V v2 = v1;

static constexpr union U c1 = { .f = HELLO };
static constexpr union U c2 = c1;
static constexpr union X x1 = { .f = { 1, "abc" } };
static const union X x2 = x1;

__attribute__ ((noipa)) const volatile char *
hide (const void *p)
{
  return p;
}

__attribute__ ((noipa)) char
get_u2 (void)
{
  return u2.raw[4];
}

__attribute__ ((noipa)) char
get_u2_index (int i)
{
  return u2.raw[i];
}

__attribute__ ((noipa)) char
get_member (void)
{
  return n1.u.raw[4] + n2.u.raw[5];
}

__attribute__ ((noipa)) char
get_past_end (void)
{
  return u2.raw[6] + u3.raw[7];
}

__attribute__ ((noipa)) int
get_int (const void *p)
{
  return *(const int *) p;
}

/* Reads through a pointer let these objects live in a register.  */
__attribute__ ((noipa)) int
get_constexpr (void)
{
  constexpr union U c = c2;
  return *(const int *) &c;
}

__attribute__ ((noipa)) int
get_constexpr_copy (void)
{
  union U u = c2;
  return *(const int *) &u;
}

__attribute__ ((noipa)) int
get_local (void)
{
  const union U a = u2;
  const union U b = a;
  return *(const int *) &b;
}

__attribute__ ((noipa)) int
get_constexpr_tail (void)
{
  constexpr union X x = x1;
  return ((const int *) &x)[1];
}

__attribute__ ((noipa)) int
get_tail (void)
{
  union X x = x2;
  return x.i[0] == 1 ? x.i[1] : 0;
}

static void
check (const void *p, int size)
{
  const volatile char *q = hide (p);
  for (int i = 0; i < size; i++)
    if (q[i] != (i < 5 ? "hello"[i] : 0))
      __builtin_abort ();
}

int
main (void)
{
  union U u = u2;
  union U n = n1.u;
  union V v = v2;
  constexpr union U c = c2;
  static constexpr union U s = c2;
  union U cc = c;
  int first = get_int (&u1);

  check (&u2, sizeof (u2));
  check (&u3, sizeof (u3));
  check (&n1.u, sizeof (n1.u));
  check (&n2.u, sizeof (n2.u));
  check (&c2, sizeof (c2));
  check (&u, sizeof (u));
  check (&n, sizeof (n));
  check (&c, sizeof (c));
  check (&s, sizeof (s));
  check (&cc, sizeof (cc));

  if (get_u2 () != 'o' || get_u2_index (4) != 'o' || get_u2_index (7) != 0)
    __builtin_abort ();
  if (get_member () != 'o' || get_past_end () != 0)
    __builtin_abort ();
  if (n1.z != 1 || n1.y != 2 || n2.z != 1 || n2.y != 2)
    __builtin_abort ();
  if (get_constexpr () != first
      || get_constexpr_copy () != first
      || get_local () != first)
    __builtin_abort ();
  if (get_constexpr_tail () != get_int (&x1.raw[4])
      || get_tail () != get_int (&x1.raw[4])
      || get_int (&x2.raw[4]) != get_int (&x1.raw[4])
      || x2.raw[6] != 'c')
    __builtin_abort ();
  if (v2.i != get_int (&v1) || v.i != get_int (&v1) || v2.raw[6] != 0)
    __builtin_abort ();
  return 0;
}
