/* PR middle-end/128630 */
/* { dg-do run } */
/* { dg-additional-options "-Wno-psabi" } */

/* The elements of a selector are unsigned numbers even when their type is
   signed, so an 8-bit selector can't reach the second of two inputs with 256
   elements each.  */

typedef signed char V __attribute__((vector_size (256)));
typedef signed char W __attribute__((vector_size (16)));

#define A(f, n) (signed char) (f (n))
#define B(f, n) A (f, n), A (f, n + 1), A (f, n + 2), A (f, n + 3)
#define C(f, n) B (f, n), B (f, n + 4), B (f, n + 8), B (f, n + 12)
#define D(f, n) C (f, n), C (f, n + 16), C (f, n + 32), C (f, n + 48)
#define E(f) { D (f, 0), D (f, 64), D (f, 128), D (f, 192) }

#define UP(n) (n)		/* 0 to 127, then -128 to -1.  */
#define UP1(n) ((n) + 1)	/* Likewise, and back to 0 at the end.  */
#define UPM(n) ((n) - 128)	/* -128 to 127.  */
#define DOWN(n) (255 - (n))	/* -1 to -128, then 127 to 0.  */
#define TWO(n) ((n) & 1 ? -(n) : (n)) /* Two interleaved series.  */
#define SAME(n) (-1)
#define TAIL(n) ((n) < 3 ? (n) - 1 : 5)

#define TEST(f)								\
__attribute__((noipa)) V						\
fold_##f (void)								\
{									\
  V z = {}, m = E (f);							\
  return __builtin_shuffle (z + 7, z, m);				\
}									\
									\
__attribute__((noipa)) V						\
perm_##f (V a, V b)							\
{									\
  V m = E (f);								\
  return __builtin_shuffle (a, b, m);					\
}									\
									\
__attribute__((noipa)) W						\
short_##f (W a, W b)							\
{									\
  W m = { C (f, 0) };							\
  return __builtin_shuffle (a, b, m);					\
}									\
									\
static void								\
check_##f (V a, V b, W c, W d)						\
{									\
  V x = fold_##f (), y = perm_##f (a, b);				\
  W w = short_##f (c, d);						\
  for (int i = 0; i < 256; i++)						\
    if (x[i] != 7 || y[i] != a[f (i) & 255])				\
      __builtin_abort ();						\
  for (int i = 0; i < 16; i++)						\
    if (w[i] != (f (i) & 16 ? d : c)[f (i) & 15])			\
      __builtin_abort ();						\
}

TEST (UP)
TEST (UP1)
TEST (UPM)
TEST (DOWN)
TEST (TWO)
TEST (SAME)
TEST (TAIL)

int
main (void)
{
  V a, b;
  W c, d;

  for (int i = 0; i < 256; i++)
    {
      a[i] = i;
      b[i] = i ^ 85;
    }
  for (int i = 0; i < 16; i++)
    {
      c[i] = i;
      d[i] = i + 16;
    }

  check_UP (a, b, c, d);
  check_UP1 (a, b, c, d);
  check_UPM (a, b, c, d);
  check_DOWN (a, b, c, d);
  check_TWO (a, b, c, d);
  check_SAME (a, b, c, d);
  check_TAIL (a, b, c, d);
  return 0;
}
