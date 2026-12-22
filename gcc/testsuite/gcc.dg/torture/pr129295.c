/* PR ipa/129295 */
/* { dg-do run } */
/* { dg-additional-options "-fno-early-inlining" } */

/* An argument changes its sign on the way through nested inlined calls.  The
   range that is known for it at the outermost call has to follow the change
   before a wider parameter extends the value.  */

volatile int v;
int count;

__attribute__ ((noinline)) void
marker (void)
{
  count++;
}

/* Pass a value of type SRC on as an A, a B, and an L, and call marker () if it
   is VALUE at the end.  The stores keep the functions large enough that they
   are inlined from the outside in.  */

#define CHAIN(name, src, a, b, l, value) \
  static void \
  name##_3 (l x) \
  { \
    v = 1; \
    v = 2; \
    if (x == (l) (b) (a) (src) (value)) \
      marker (); \
    v = 3; \
    v = 4; \
  } \
  \
  static void \
  name##_2 (b x) \
  { \
    v = 1; \
    v = 2; \
    name##_3 (x); \
    v = 3; \
    v = 4; \
  } \
  \
  static void \
  name##_1 (a x) \
  { \
    v = 1; \
    name##_2 (x); \
  } \
  \
  src name##_src; \
  \
  __attribute__ ((noinline)) void \
  name (void) \
  { \
    name##_1 (name##_src); \
  } \
  \
  static void \
  test_##name (void) \
  { \
    count = 0; \
    name##_src = value; \
    name (); \
    if (count != 1) \
      __builtin_abort (); \
    name##_src = 1; \
    name (); \
    if (count != 1) \
      __builtin_abort (); \
  }

CHAIN (c_u_i_ll, signed char, unsigned int, int, long long, -10)
CHAIN (c_u_i_ull, signed char, unsigned int, int, unsigned long long, -10)
CHAIN (c_i_u_ll, signed char, int, unsigned int, long long, -10)
CHAIN (c_i_u_ull, signed char, int, unsigned int, unsigned long long, -10)
CHAIN (s_u_i_ll, short, unsigned int, int, long long, -300)
CHAIN (c_us_s_i, signed char, unsigned short, short, int, -10)
CHAIN (c_s_us_i, signed char, short, unsigned short, int, -10)

int
main (void)
{
  test_c_u_i_ll ();
  test_c_u_i_ull ();
  test_c_i_u_ll ();
  test_c_i_u_ull ();
  test_s_u_i_ll ();
  test_c_us_s_i ();
  test_c_s_us_i ();
  return 0;
}
