/* { dg-do run } */
/* { dg-additional-options "-fno-early-inlining" } */

/* f<N>() stores a value that depends on its parameter in a structure, and
   g<N>() tests it.  The argument that h<N>() passes to f<N>() has another type.
   When f<N>() is inlined into h<N>(), the value must still be computed in the
   type of f<N>()'s parameter.  The other callers keep f<N>() and g<N>() from
   being inlined too early.  */

#define noinline __attribute__ ((noinline))
#define noipa __attribute__ ((noipa))

typedef unsigned long long ull;

int passed, z, w[64];

noipa void
pass (int n)
{
  passed |= 1 << n;
}

#define TEST(N, VALUE_T, PARM_T, ARG_T, ARG, VALUE, COND)		\
struct s##N { VALUE_T v; int pad; };					\
									\
static int								\
g##N (struct s##N *s)							\
{									\
  z += s->pad;								\
  if (!(COND))								\
    return 0;								\
  pass (N);								\
  return 1;								\
}									\
									\
static int								\
f##N (PARM_T p, int n)							\
{									\
  struct s##N s = { 0, 0 };						\
  s.v = VALUE;								\
  s.pad = n;								\
  return g##N (&s);							\
}									\
									\
static noinline int							\
h##N (ARG_T a, int n)							\
{									\
  return f##N (a, n);							\
}									\
									\
noipa int								\
run##N (int c)								\
{									\
  int r = 0;								\
  for (int i = 0; i < c; i++)						\
    r += h##N (ARG, i);							\
  return r;								\
}									\
									\
noipa int								\
other_f##N (int c, PARM_T *q)						\
{									\
  int r = 0;								\
  for (int i = 0; i < c; i++)						\
    r += f##N (q[i], i) + f##N (q[i + 1], i);				\
  return r;								\
}									\
									\
noipa int								\
other_g##N (int c, struct s##N *q)					\
{									\
  int r = 0;								\
  for (int i = 0; i < c; i++)						\
    r += g##N (q + i) + g##N (q + i + 1);				\
  return r;								\
}

/* 0x7ffffffd in unsigned int, 0xfffffffe in int.  */
TEST (0, unsigned int, unsigned int, int, -5, p / 2, s->v < 0x80000000u)

/* 0x200000000 in unsigned long long, zero in unsigned int.  */
TEST (1, ull, ull, unsigned int, 0x80000000u, p * 4, s->v > 0xffffffffull)

/* 1000 in unsigned int, 232 in unsigned char.  */
TEST (2, unsigned int, unsigned int, unsigned char, 200, p * 5, s->v == 1000)

/* No operation, but the argument goes through unsigned int and has to be
   zero-extended to unsigned long long.  */
struct s3 { ull v; int pad; };

static int
g3 (struct s3 *s, int n)
{
  z += s->pad;
  w[n & 63] += n * 7;
  w[(n + 3) & 63] ^= n * 9;
  z += n * 5;
  w[(n + 9) & 63] |= z;
  if (s->v >= 0x100000000ull)
    return 0;
  pass (3);
  return 1;
}

static int
f3 (ull p, int n)
{
  struct s3 s = { 0, 0 };
  s.v = p;
  s.pad = n;
  return g3 (&s, n);
}

static int
m3 (unsigned int u, int n)
{
  int r = 0;
  for (int i = 0; i < 3; i++)
    r += f3 (u, n);
  return r;
}

static noinline int
h3 (int a, int n)
{
  return m3 (a, n);
}

noipa int
run3 (int c)
{
  int r = 0;
  for (int i = 0; i < c; i++)
    r += h3 (-5, i);
  return r;
}

noipa int
other_f3 (int c, ull *q)
{
  int r = 0;
  for (int i = 0; i < c; i++)
    r += f3 (q[i], i) + f3 (q[i + 1], i);
  return r;
}

noipa int
other_g3 (int c, struct s3 *q)
{
  int r = 0;
  for (int i = 0; i < c; i++)
    r += g3 (q + i, i) + g3 (q + i + 1, i);
  return r;
}

int
main (void)
{
  run0 (10);
  run1 (10);
  run2 (10);
  run3 (10);
  if (passed != 15)
    __builtin_abort ();
  return 0;
}
