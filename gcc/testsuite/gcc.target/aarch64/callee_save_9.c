/* { dg-do compile } */
/* { dg-options "-O2" } */

/* Each case keeps two values live across a call.  Once x19 is saved for a
   case, x20 can share its stp and ldp, whether or not another case already
   uses x20.  Pricing x20 higher for the later cases makes each of them take
   a new register that x19 can't be paired with, plus a larger frame.  */

void use (long *, long);
extern long t1[], t2[], t3[], t4[], t5[], t6[];

#define CASE(N, T)			\
  case N:				\
    {					\
      long x = a[N], y = a[N + 9];	\
      use (T, x * y);			\
      T[x] = y;				\
      break;				\
    }

void
f (long *a, int c)
{
  switch (c)
    {
    CASE (0, t1)
    CASE (1, t2)
    CASE (2, t3)
    CASE (3, t4)
    CASE (4, t5)
    CASE (5, t6)
    }
}

/* { dg-final { scan-assembler {\tstp\tx19, x20, \[sp, 16\]} } } */
/* { dg-final { scan-assembler-not {\mx2[1-8]\M} } } */
