/* { dg-do compile } */
/* { dg-options "-O2 -mbig-endian" } */

/* To avoid needing big-endian header files.  */
#pragma GCC aarch64 "arm_sve.h"

/* The first element isn't in the lowpart of the register, and the store has to
   write that one.  */

void
store_u8 (unsigned char *ptr, svuint8_t x)
{
  svst1_u8 (svptrue_pat_b8 (SV_VL1), ptr, x);
}

void
store_u32 (unsigned int *ptr, svuint32_t x)
{
  svst1_u32 (svptrue_pat_b32 (SV_VL1), ptr, x);
}

void
store_u64 (unsigned long *ptr, svuint64_t x)
{
  svst1_u64 (svptrue_pat_b64 (SV_VL1), ptr, x);
}

/* { dg-final { scan-assembler {\tst1b\tz0\.b, p[0-7], \[x0\]\n} } } */
/* { dg-final { scan-assembler {\tst1w\tz0\.s, p[0-7], \[x0\]\n} } } */
/* { dg-final { scan-assembler {\tst1d\tz0\.d, p[0-7], \[x0\]\n} } } */
