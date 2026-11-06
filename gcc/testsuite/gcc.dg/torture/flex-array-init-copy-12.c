/* An automatic initializer can hold a copied object with data for a flexible
   array member next to values that aren't constant.  The data is stored
   separately then, whether it ends with an element or inside of one.  The part
   of the data that's inside of the copy can also be zero.  */
/* { dg-do run } */
/* { dg-options "-std=gnu23" } */

#define TEST(P, T, ...)							\
struct __attribute__((aligned (16))) P##_f { char c; T d[]; };		\
struct P##_n { int z; struct P##_f f; int e; };				\
constexpr struct P##_f P##_c = { 5, __VA_ARGS__ };			\
static const struct P##_f P##_s = { 5, __VA_ARGS__ };			\
									\
__attribute__((noipa)) struct P##_n					\
P##_1 (int x)								\
{									\
  return (struct P##_n) { x, P##_c, 2 };					\
}									\
									\
__attribute__((noipa)) struct P##_n					\
P##_2 (int x)								\
{									\
  struct P##_n n = { .f = P##_c, .z = 3, .e = x };			\
  return n;								\
}									\
									\
__attribute__((noipa)) void						\
P##_3 (struct P##_n *p, int x)						\
{									\
  *p = (struct P##_n) { x, P##_c, 2 };					\
}									\
									\
__attribute__((noipa)) void						\
P##_4 (struct P##_f *p)							\
{									\
  struct P##_f a[2] = { P##_c, P##_s };					\
  __builtin_memcpy (p, a, sizeof a);					\
}									\
									\
__attribute__((noipa)) void						\
P##_check (const struct P##_f *p)						\
{									\
  const __SIZE_TYPE__ start = __builtin_offsetof (struct P##_f, d);	\
  if (p->c != 5								\
      || __builtin_memcmp ((const char *) p + start,			\
			   (const char *) &P##_s + start,		\
			   sizeof (*p) - start) != 0)			\
    __builtin_abort ();							\
}									\
									\
__attribute__((noipa)) void						\
P##_test (void)								\
{									\
  struct P##_n n[2] = { P##_1 (3), P##_2 (2) };				\
  struct P##_f a[2];							\
  struct { struct P##_n n; int guard; } m;				\
  __builtin_memset (&m, 0x55, sizeof m);				\
  P##_3 (&m.n, 3);							\
  P##_4 (a);								\
  P##_check (&n[0].f);							\
  P##_check (&n[1].f);							\
  P##_check (&m.n.f);							\
  P##_check (&a[0]);							\
  P##_check (&a[1]);							\
  if (n[0].z != 3 || n[0].e != 2 || n[1].z != 3 || n[1].e != 2		\
      || m.n.z != 3 || m.n.e != 2					\
      || m.guard != (int) 0x55555555)					\
    __builtin_abort ();							\
}

struct E { long l; int i; };
struct H { char h[6]; };
struct B { char b[20]; };

TEST (c, char, { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17 })
TEST (s, char, "0123456789abcdefg")
TEST (i, int, { 1, 2, 3, 4, 5 })
TEST (e, struct E, { { 1, 2 }, { 3, 4 }, { 5, 6 } })
TEST (z, short, { [7] = 1 })
TEST (h, struct H, { [3] = { { 1 } } })
TEST (h2, struct H, { [0] = { { 1, 2 } }, [3] = { { 1 } } })
TEST (b, struct B, { [0] = { { [15] = 1 } } })

/* The data can also lie behind the end of a nested struct but inside of the
   struct around it.  */
struct S { char c; char d[]; };
struct __attribute__((aligned (16))) N { long long z; struct S s; };
struct M { struct N n; int e; };
constexpr struct N cn = { 7, { 5, "0123456789" } };

__attribute__((noipa)) void
check_nested (const struct M *m, int x)
{
  if (m->n.z != 7 || m->n.s.c != 5
      || __builtin_memcmp (m->n.s.d, "0123456", 7) || m->e != x)
    __builtin_abort ();
}

__attribute__((noipa)) void
nested_test (int x)
{
  struct M m = { cn, x };
  check_nested (&m, x);
}

/* Fill the stack with garbage for the function that's called next.  */
__attribute__((noipa)) void
dirty_stack (void)
{
  volatile char buf[512];
  for (int i = 0; i < 512; i++)
    buf[i] = 0x55;
}

/* The copy of this union ends inside of a zero element.  The elements in front
   of it have a value for each of their bytes.  */
union V { struct H d[]; char pad[15]; };
struct W { union V a[2]; int e; };
#define V_INIT								\
  { .d = { { { 1, 2, 3, 4, 5, 6 } }, { { 7, 8, 9, 10, 11, 12 } },	\
	   [3] = { { 13 } } } }
constexpr union V cv = V_INIT;
static const union V sv = V_INIT;

__attribute__((noipa)) void
set_union (struct W *w, int x)
{
  *w = (struct W) { { cv, sv }, x };
}

__attribute__((noipa)) void
union_test (void)
{
  struct W w;
  __builtin_memset (&w, 0x55, sizeof w);
  dirty_stack ();
  set_union (&w, 1);
  if (__builtin_memcmp (&w.a[0], &sv, sizeof sv)
      || __builtin_memcmp (&w.a[1], &sv, sizeof sv)
      || w.e != 1)
    __builtin_abort ();
}

/* GCC doesn't know the bytes of an element with the other storage order.  */
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define REVERSE __attribute__((packed, scalar_storage_order ("big-endian")))
#else
#define REVERSE __attribute__((packed, scalar_storage_order ("little-endian")))
#endif
union REVERSE R { int d[]; char pad[10]; };
struct Q { char z; union R r; char e; };
constexpr union R cr = { .d = { 1, 2, 0, 3 } };
static const union R sr = { .d = { 1, 2, 0, 3 } };

__attribute__((noipa)) void
set_reversed (struct Q *q, int x)
{
  struct Q a[2] = { { x, cr, 2 }, { x, sr, 2 } };
  __builtin_memcpy (q, a, sizeof a);
}

__attribute__((noipa)) void
reversed_test (void)
{
  struct Q q[2];
  dirty_stack ();
  set_reversed (q, 1);
  if (__builtin_memcmp (&q[0].r, &sr, sizeof sr)
      || __builtin_memcmp (&q[1].r, &sr, sizeof sr))
    __builtin_abort ();
}

int
main (void)
{
  c_test ();
  s_test ();
  i_test ();
  e_test ();
  z_test ();
  h_test ();
  h2_test ();
  b_test ();
  nested_test (3);
  union_test ();
  reversed_test ();
  return 0;
}
