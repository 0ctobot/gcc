/* { dg-do run } */
/* { dg-options "-O2 -mclzero" } */

/* Verify that the compiler knows which memory clzero writes: all of the 64-byte
   line that contains the address, even if the address isn't aligned.  */

#include <x86intrin.h>

int lines[32] __attribute__ ((aligned (64)));

__attribute__ ((noipa)) void
store_again (int *p)
{
  p[1] = 5;
  _mm_clzero (p);
  p[1] = 5;
}

__attribute__ ((noipa)) int
load_again (int *p)
{
  int first = p[1];
  _mm_clzero (p + 9);
  return first - p[1];
}

__attribute__ ((noipa)) int
load_stored (void)
{
  lines[3] = 6;
  lines[16] = 7;
  _mm_clzero (&lines[9]);
  return lines[3] + lines[16];
}

int
main (void)
{
  if (!__builtin_cpu_supports ("clzero"))
    return 0;

  store_again (lines);
  if (lines[1] != 5)
    __builtin_abort ();

  if (load_again (lines) != 5)
    __builtin_abort ();

  if (load_stored () != 7)
    __builtin_abort ();

  return 0;
}
