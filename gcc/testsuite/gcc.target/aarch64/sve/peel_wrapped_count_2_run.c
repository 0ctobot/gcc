/* { dg-do run { target { aarch64_sve_hw && aarch64*-*-linux* } } } */
/* { dg-options "-O3 -msve-vector-bits=2048" } */

/* With 2048-bit vectors, the VF is 256 and one more iteration has to be left
   for the scalar loop since there's a gap behind the last element of C.  A
   minimum of 257 iterations doesn't fit in the 8-bit count.  The loop has two
   versions since the load from B must be aligned, and the check that chooses
   between them is the only one that keeps a short loop out of the vector
   code.  */

#include <sys/prctl.h>

#ifndef PR_SVE_SET_VL
#define PR_SVE_SET_VL 50
#endif
#ifndef PR_SVE_VL_LEN_MASK
#define PR_SVE_VL_LEN_MASK 0xffff
#endif

typedef unsigned char u8;

__attribute__ ((noipa)) int
f (u8 *restrict a, u8 *b, u8 *c, u8 n)
{
  int i = 0;
  do
    {
      if (b[2 * i] == 77)
	return i;
      a[i] = c[2 * i] + 1;
      i++;
    }
  while (--n);
  return -1;
}

static u8 a[1024], c[1024];
static u8 b[1024] __attribute__ ((aligned (1024)));

int
main (void)
{
  /* The code generation assumes 2048-bit vectors.  */
  int vl = prctl (PR_SVE_SET_VL, 256);
  if (vl < 0 || (vl & PR_SVE_VL_LEN_MASK) != 256)
    return 0;

  for (int i = 0; i < 1024; i++)
    c[i] = i % 64;

  for (int n = 0; n < 256; n++)
    {
      int count = n ? n : 256;
      __builtin_memset (a, 0xee, sizeof (a));
      if (f (a, b, c, n) != -1)
	__builtin_abort ();
      for (int i = 0; i < 1024; i++)
	if (a[i] != (i < count ? 2 * i % 64 + 1 : 0xee))
	  __builtin_abort ();
    }
  return 0;
}
