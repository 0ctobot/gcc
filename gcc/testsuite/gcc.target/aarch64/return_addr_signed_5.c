/* { dg-do compile } */
/* { dg-require-effective-target lp64 } */
/* { dg-options "-O2 -march=armv9-a+sve -mtune=cortex-x4 -mbranch-protection=pac-ret" } */

/* The slot of the return address lies above the saved SVE registers, where a
   load can't address it from the stack pointer, so the address is in another
   register.  The load must still come before the epilogue deallocates the
   slot.  */

#include <arm_sve.h>

extern void *caller;

svfloat32_t
f (svfloat32_t a, svfloat32_t b)
{
  asm volatile ("" ::: "z8", "z20");
  caller = __builtin_return_address (0);
  svbool_t pg = svptrue_b32 ();
  return svmul_x (pg, svadd_x (pg, a, b), b);
}

/* { dg-final { scan-assembler {\tldr\tx[0-9]+, \[x[0-9]+, 8\]\n} } } */
/* { dg-final { scan-assembler-not {\tldp\tx29, x30, \[sp\], 16\n(?:.*\n)*\tldr\tx[0-9]+, \[x[0-9]+, 8\]\n} } } */
