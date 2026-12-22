/* { dg-do compile } */
/* { dg-options "-O3 -fno-vect-cost-model" } */

/* The index is unsigned, but the offsets of the other lanes from the first
   one are negative.  */

#define N 1024

#define LOOP(NAME, T, BODY)			\
  void __attribute__ ((noipa))			\
  NAME##_##T (int n)				\
  {						\
    for (unsigned int i = n; i-- > 0;)		\
      BODY;					\
  }

#define TEST(T)						\
  T a_##T[N], b_##T[N];					\
  LOOP (load, T, b_##T[i] = a_##T[2 * i + 3] + 1)	\
  LOOP (store, T, b_##T[2 * i + 3] = a_##T[i] + 1)	\
  LOOP (update, T, b_##T[2 * i + 1] += a_##T[i])

TEST (char)
TEST (short)
TEST (int)
TEST (float)

/* { dg-final { scan-assembler {\tld1b\t[^\n]*, sxtw\]} } } */
/* { dg-final { scan-assembler {\tst1b\t[^\n]*, sxtw\]} } } */
/* { dg-final { scan-assembler {\tld1h\t[^\n]*, sxtw(?: 1)?\]} } } */
/* { dg-final { scan-assembler {\tst1h\t[^\n]*, sxtw(?: 1)?\]} } } */
/* { dg-final { scan-assembler {\tld1w\t[^\n]*, sxtw(?: 2)?\]} } } */
/* { dg-final { scan-assembler {\tst1w\t[^\n]*, sxtw(?: 2)?\]} } } */
/* { dg-final { scan-assembler-not {z[0-9]+\.s, uxtw} } } */
