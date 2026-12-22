/* { dg-do run } */
/* { dg-require-effective-target indirect_jumps } */

/* A value above the check turns out to be equal to the checked value, but the
   check isn't reached from there since leave () doesn't return.  */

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

N __attribute__((const)) static unsigned
same (unsigned w)
{
  return w;
}

N void
multiply (unsigned w, unsigned a, unsigned b)
{
  unsigned v = w * 3;

  leave (SAME (w, a, b) * 3 > 7);
  if (v > 7)
    __builtin_unreachable ();
  use (v);
}

N void
swap (unsigned w, unsigned a, unsigned b)
{
  unsigned v = __builtin_bswap32 (w);

  leave (__builtin_bswap32 (SAME (w, a, b)) > 7);
  if (v > 7)
    __builtin_unreachable ();
  use (v);
}

N void
earlier_block (unsigned z, unsigned a, unsigned b, volatile int *p)
{
  unsigned w = z * 5;

  if (p)
    *p = 1;
  unsigned v = w ^ 3;
  leave (((SAME (z, a, b) * 5) ^ 3) > 7);
  if (v > 7)
    __builtin_unreachable ();
  use (v);
}

N void
call (unsigned w, unsigned a, unsigned b)
{
  unsigned v = same (w);

  leave (same (SAME (w, a, b)) > 7);
  if (v > 7)
    __builtin_unreachable ();
  use (v);
}

N void
branch (unsigned w, unsigned a, unsigned b, int x)
{
  unsigned v = __builtin_bswap32 (w);

  if (x)
    {
      leave (__builtin_bswap32 (SAME (w, a, b)) > 7);
      __builtin_trap ();
    }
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
  if (!setjmp (env))
    earlier_block (100, 5, 7, 0);
  if (!setjmp (env))
    call (100, 5, 7);
  if (!setjmp (env))
    branch (1, 5, 7, 1);
  return 0;
}
