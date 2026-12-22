/* { dg-do compile } */
/* { dg-options "-O2 -mbig-endian" } */

/* To avoid needing big-endian header files.  */
#pragma GCC aarch64 "arm_sve.h"

/* The loaded element has to become the first one of the register, which isn't
   in the lowpart.  */

svuint8_t
load_u8 (unsigned char *ptr)
{
  return svld1_u8 (svptrue_pat_b8 (SV_VL1), ptr);
}

svuint32_t
load_u32 (unsigned int *ptr)
{
  return svld1_u32 (svptrue_pat_b32 (SV_VL1), ptr);
}

svuint64_t
load_u64 (unsigned long *ptr)
{
  return svld1_u64 (svptrue_pat_b64 (SV_VL1), ptr);
}

/* { dg-final { scan-assembler {\tld1b\tz0\.b, p[0-7]/z, \[x0\]\n} } } */
/* { dg-final { scan-assembler {\tld1w\tz0\.s, p[0-7]/z, \[x0\]\n} } } */
/* { dg-final { scan-assembler {\tld1d\tz0\.d, p[0-7]/z, \[x0\]\n} } } */
