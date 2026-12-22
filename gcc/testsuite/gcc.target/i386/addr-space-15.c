/* The part of a complex number and the result of merging byte loads have a type
   without an address space, although the pointer has one.  Rewriting their
   address in a loop used to lose the segment.  */
/* { dg-do compile { target { ! ia32 } } } */
/* { dg-options "-O2" } */

int
imaginary_part (_Complex int __seg_gs *p, long n)
{
  int s = 0;
  for (long i = 0; i < n; i++)
    s += __imag__ p[i];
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

/* { dg-final { scan-assembler {%gs:} } } */
/* { dg-final { scan-assembler-not {\n\t(?!lea)[a-z][a-z0-9]*[ \t]+(?![^\n]*%gs:)[^\n]*\(%} } } */
