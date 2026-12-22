/* { dg-do run } */
/* { dg-require-effective-target indirect_jumps } */

/* Invariant motion moves the checked value in front of a call that doesn't
   return, where the check says nothing about it.  */

#include <setjmp.h>

#define N __attribute__((noipa))

/* This is X, which the first passes don't see.  */
#define SAME(X, A, B) \
  ({ unsigned t_ = (A) + (X); t_ += (B); t_ -= (A); t_ -= (B); t_; })

static jmp_buf env;
unsigned buf[8];

N static void
leave (int above)
{
  if (!above)
    __builtin_abort ();
  longjmp (env, 1);
}

N static void
use (unsigned v)
{
  __builtin_abort ();
}

N void
multiply (unsigned w, unsigned i, unsigned a, unsigned b, int n)
{
  do
    {
      buf[i] = w;
      leave (buf[SAME (i, a, b)] * 3 > 7);
      unsigned v = w * 3;
      if (v > 7)
	__builtin_unreachable ();
      use (v);
    }
  while (--n);
}

N void
swap (unsigned w, unsigned i, unsigned a, unsigned b, int n)
{
  do
    {
      buf[i] = w;
      leave (__builtin_bswap32 (buf[SAME (i, a, b)]) > 7);
      unsigned v = __builtin_bswap32 (w);
      if (v > 7)
	__builtin_unreachable ();
      use (v);
    }
  while (--n);
}

N void
loop (unsigned w, unsigned a, unsigned b, int n)
{
  do
    {
      leave (SAME (w, a, b) * 3 > 7);
      unsigned v = w * 3;
      if (v > 7)
	__builtin_unreachable ();
      use (v);
    }
  while (--n);
}

int
main (void)
{
  if (!setjmp (env))
    multiply (100, 3, 5, 7, 3);
  if (!setjmp (env))
    swap (1, 3, 5, 7, 3);
  if (!setjmp (env))
    loop (100, 5, 7, 4);
  return 0;
}
