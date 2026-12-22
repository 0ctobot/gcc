/* { dg-do run } */
/* { dg-options "-O2 -march=armv8-a -mno-outline-atomics -mtrack-speculation" } */

/* After a mismatch, a 128-bit compare-and-swap stores the value that it loaded
   and tests whether this worked.  That test must not turn the result into a
   success.  */

typedef unsigned __int128 ti;

ti v = 5;

__attribute__((noipa)) _Bool
cas (ti *p, ti expected, ti desired)
{
  return __sync_bool_compare_and_swap (p, expected, desired);
}

int
main (void)
{
  if (cas (&v, 6, 7)
      || cas (&v, (ti) 1 << 64 | 5, 7)
      || v != 5)
    __builtin_abort ();
  if (!cas (&v, 5, 7) || v != 7)
    __builtin_abort ();
  return 0;
}
