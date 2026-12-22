/* { dg-do run } */
/* { dg-require-effective-target indirect_jumps } */

/* The value is out of range on a path that ends in a call that doesn't return.
   All uses of the value and the end of the function are below a check, but this
   path isn't.  */

#include <setjmp.h>

#define N __attribute__((noipa))

static jmp_buf env;
static int seen;

static inline _Bool
to_bool (unsigned v)
{
  if (v > 1)
    __builtin_unreachable ();
  return v;
}

N __attribute__((noreturn)) static void
die (void)
{
  if (seen != 1)
    __builtin_abort ();
  longjmp (env, 1);
}

N static void
use (int r)
{
  seen = r;
}

/* This doesn't return either, but it isn't declared like that.  */

N static void
last (int r)
{
  seen = r;
  die ();
}

N int
noreturn_call (unsigned v, _Bool d, _Bool e)
{
  int r = 1;

  if (d)
    r = to_bool (v);
  use (r);
  if (e)
    die ();
  return to_bool (v);
}

N int
call (unsigned v, _Bool d)
{
  int r = d ? to_bool (v) : 1;

  last (r);
  return to_bool (v);
}

N int
loop (unsigned v, const _Bool *d)
{
  do
    last (*d++ ? to_bool (v) : 1);
  while (to_bool (v));
  return 0;
}

int
main (void)
{
  static const _Bool zero[4];

  if (!setjmp (env))
    noreturn_call (6, 0, 1);
  if (!setjmp (env))
    call (6, 0);
  if (!setjmp (env))
    loop (6, zero);
  return 0;
}
