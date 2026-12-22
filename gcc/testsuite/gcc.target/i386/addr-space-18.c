/* The result of merging byte loads has a type without an address space, even
   though the pointer has one.  Making the load conditional for the vectorizer
   used to lose the segment and crash the compiler.  */
/* { dg-do compile { target { ! ia32 } } } */
/* { dg-options "-O3 -mavx2 -mno-avx512f" } */

unsigned
merged_bytes (unsigned char __seg_gs *p, int *q, long n)
{
  unsigned s = 0;
  for (long i = 0; i < n; i++, p += 4)
    if (q[i] > 3)
      s += p[4] | p[5] << 8 | p[6] << 16 | (unsigned) p[7] << 24;
  return s;
}

/* { dg-final { scan-assembler {vpmaskmovd\t%gs:} } } */
