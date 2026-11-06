/* A copy of a union with a bigger member includes the part of a flexible array
   member's data that's inside the union.  It's the same for a static copy,
   which takes the data from the initializer, as for a copy at run time.  */
/* { dg-do run } */
/* { dg-options "-std=gnu11" } */

typedef __CHAR16_TYPE__ char16;
struct S { int a; char s[]; };
struct H { int a; char16 s[]; };
struct T { int a, b, c; };
struct E { long long l; struct S s; };
union U { struct S s; char pad[16]; };
union UH { struct H h; char pad[15]; };
union UP { char pad[2 * sizeof (int *)]; int *p[]; };
union UT { struct T t[]; char pad[20]; };
union V { int x[2]; int f[]; };
struct N { union U u; int z; };

static int g[4];

static const union U u1 = { .s = { 1, "abcdefghijkl" } };
static const union U u2 = { .s = { 1, "abcdefghijklmnopqrstuvw" } };
static const union UH h = { .h = { 1, u"abcdefghijkl" } };
static const union UP p = { .p = { &g[1], &g[2], &g[3] } };
static const union UT t = { .t = { { 1, 2, 3 }, { 4, 5, 6 } } };
static const union V v = { .f = { 1, 2, 3, 4 } };
static const struct E e = { 1, { 2, "abcdefgh" } };

int g0 = 10;
union U cu1 = u1;
int g1 = 11;
union U cu2 = u2;
int g2 = 12;
union UH ch = h;
int g3 = 13;
union UP cp = p;
int g4 = 14;
union UT ct = t;
int g5 = 15;
union V cv = v;
int g6 = 16;
struct E ce = e;
int g7 = 17;
struct N n = { u2, 3 };
union U a[2] = { u2, u1 };
int g8 = 18;

__attribute__((noipa)) void
check (const void *copy, const void *orig, __SIZE_TYPE__ size)
{
  char buf[64];
  __builtin_memcpy (buf, orig, size);
  if (__builtin_memcmp (copy, buf, size) != 0)
    __builtin_abort ();
}

int
main (void)
{
  check (&cu1, &u1, sizeof u1);
  check (&cu2, &u2, sizeof u2);
  check (&ch, &h, sizeof h);
  check (&cp, &p, sizeof p);
  check (&ct, &t, sizeof t);
  check (&cv, &v, sizeof v);
  check (&ce, &e, sizeof e);
  check (&n.u, &u2, sizeof u2);
  check (&a[0], &u2, sizeof u2);
  check (&a[1], &u1, sizeof u1);
  if (cu2.s.s[2] != 'c' || cp.p[1] != &g[2] || cv.x[1] != 2 || n.z != 3)
    __builtin_abort ();
  if (g0 != 10 || g1 != 11 || g2 != 12 || g3 != 13 || g4 != 14 || g5 != 15
      || g6 != 16 || g7 != 17 || g8 != 18)
    __builtin_abort ();
  return 0;
}
