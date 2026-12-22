/* Vectorizing accesses to a named address space whose type doesn't have it,
   only the pointer, used to lose the segment or to stop with "incompatible
   types in 'PHI' argument".  */
/* { dg-do compile { target { ! ia32 } } } */
/* { dg-options "-O3 -mavx2" } */

int
imaginary_part (_Complex int __seg_gs *p, long n)
{
  int s = 0;
  for (long i = 0; i < n; i++)
    s += __imag__ p[i];
  return s;
}

int
both_parts (_Complex int __seg_gs *p, long n)
{
  int s = 0;
  for (long i = 0; i < n; i++)
    s += __imag__ p[i] + __real__ p[i];
  return s;
}

void
set_imaginary_part (_Complex int __seg_gs *p, long n)
{
  for (long i = 0; i < n; i++)
    __imag__ p[i] = 7;
}

unsigned
merged_bytes (unsigned char __seg_gs *p, long n)
{
  unsigned s = 0;
  for (long i = 0; i < n; i++, p += 4)
    s += p[0] | p[1] << 8 | p[2] << 16 | (unsigned) p[3] << 24;
  return s;
}

int
masked_load (int __seg_gs *p, int __seg_gs *mask, int n)
{
  int s = 0;
  for (int i = 0; i < n; i++)
    if (mask[i] > 3)
      s += p[i];
  return s;
}

void
masked_store (int __seg_gs *p, int __seg_gs *mask, int n)
{
  for (int i = 0; i < n; i++)
    if (mask[i] > 3)
      p[i] = i;
}

/* The same with a mask that has to be converted to the width of the data.  */

long
wide_masked_load (long __seg_gs *p, int __seg_gs *mask, int n)
{
  long s = 0;
  for (int i = 0; i < n; i++)
    if (mask[i] > 3)
      s += p[i];
  return s;
}

void
wide_masked_store (long __seg_gs *p, int __seg_gs *mask, int n)
{
  for (int i = 0; i < n; i++)
    if (mask[i] > 3)
      p[i] = i;
}

/* { dg-final { scan-assembler {vpmaskmovd\t%gs:} } } */
/* { dg-final { scan-assembler {vpmaskmovd\t%ymm[0-9]+, %ymm[0-9]+, %gs:} } } */
/* { dg-final { scan-assembler {vpmaskmovq\t%gs:} } } */
/* { dg-final { scan-assembler {vpmaskmovq\t%ymm[0-9]+, %ymm[0-9]+, %gs:} } } */
/* { dg-final { scan-assembler-not {\n\t(?!lea)[a-z][a-z0-9]*[ \t]+(?![^\n]*%gs:)[^\n]*\(%(?!rip)} } } */
