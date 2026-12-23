/* { dg-do compile } */
/* { dg-options "-O2 -mavx512f" } */

/* The intrinsic passes an undefined value for the elements that the mask
   doesn't select, but its result is defined.  Therefore, reassoc has to reuse
   a + b + c for the second sum.  */

#include <immintrin.h>

__m512i
f (const __m128i *p, __m512i *out)
{
  __m512i a = _mm512_cvtepu8_epi32 (p[0]);
  __m512i b = _mm512_cvtepu8_epi32 (p[1]);
  __m512i c = _mm512_cvtepu8_epi32 (p[2]);
  __m512i d = _mm512_cvtepu8_epi32 (p[3]);

  *out = _mm512_add_epi32 (_mm512_add_epi32 (a, b), c);
  return _mm512_add_epi32 (_mm512_add_epi32 (a, c), _mm512_add_epi32 (b, d));
}

/* { dg-final { scan-assembler-times "vpaddd" 3 } } */
