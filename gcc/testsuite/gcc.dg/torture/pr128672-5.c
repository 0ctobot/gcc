/* PR tree-optimization/128672 */
/* { dg-do run } */
/* { dg-require-effective-target int32plus } */
/* { dg-require-effective-target indirect_jumps } */

/* A product must not be computed as the negation of another one where the
   program doesn't evaluate that other product, since either of them can
   overflow.  STOP doesn't return, so nothing after it is evaluated.  */

#include <setjmp.h>

#define MIN (-__INT_MAX__ - 1)

int g, h, val, neg;
jmp_buf buf;

__attribute__ ((noipa)) void
stop (int v, int n)
{
  val = v;
  neg = n;
  longjmp (buf, 1);
}

__attribute__ ((noipa)) void
f1 (int a, int b, int p)
{
  if (p)
    {
      int k = a * b;
      stop (k, k < 0);
      g = -a * b;
    }
  else
    {
      g = -a * b;
      h = a * b;
    }
}

__attribute__ ((noipa)) void
f2 (int a, int b, int p)
{
  int t = -a;
  g = t;
  if (p)
    {
      int k = a * b;
      stop (k, k < 0);
      g = t * b;
    }
  else
    {
      g = t * b;
      h = a * b;
    }
}

__attribute__ ((noipa)) void
f3 (int a, int p)
{
  if (p)
    {
      int k = a * -4;
      stop (k, k < 0);
      g = a * 4;
    }
  else
    {
      g = a * 4;
      h = a * -4;
    }
}

__attribute__ ((noipa)) void
f4 (int a, int p)
{
  if (p)
    {
      int k = a * 4;
      stop (k, k < 0);
      g = a * -4;
    }
  else
    {
      g = a * -4;
      h = a * 4;
    }
}

#define TEST(call) \
  do									\
    {									\
      val = neg = 0;							\
      if (!setjmp (buf))						\
	call;								\
      if (val != MIN || !neg)						\
	__builtin_abort ();						\
    }									\
  while (0)

int
main (void)
{
  TEST (f1 (MIN, 1, 1));
  TEST (f2 (1, MIN, 1));
  TEST (f3 (1 << 29, 1));
  TEST (f4 (-(1 << 29), 1));
  return 0;
}
