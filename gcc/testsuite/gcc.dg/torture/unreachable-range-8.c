/* { dg-do run } */
/* { dg-require-effective-target indirect_jumps } */

/* The checked value turns out to be equal to one that's computed in front of a
   call that doesn't return, where the check says nothing about it.  */

#include <setjmp.h>

#define N __attribute__((noipa))

/* This is W, which the first passes don't see.  */
#define SAME(W, A, B) \
  ({ unsigned t_ = (A) + (W); t_ += (B); t_ -= (A); t_ -= (B); t_; })

static jmp_buf env;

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
multiply (unsigned w, unsigned a, unsigned b)
{
  unsigned s = SAME (w, a, b) * 3;

  leave (s > 7);
  unsigned v = w * 3;
  if (v > 7)
    __builtin_unreachable ();
  use (v);
}

N void
swap (unsigned w, unsigned a, unsigned b)
{
  unsigned s = __builtin_bswap32 (SAME (w, a, b));

  leave (s > 7);
  unsigned v = __builtin_bswap32 (w);
  if (v > 7)
    __builtin_unreachable ();
  use (v);
}

int
main (void)
{
  if (!setjmp (env))
    multiply (100, 5, 7);
  if (!setjmp (env))
    swap (1, 5, 7);
  return 0;
}
