/* { dg-do compile } */
/* { dg-options "-O -msve-vector-bits=256" } */

/* Each half of the elements is built in a register of its own and only fills
   the lower half of it.  Reversing the register moves the constants that a half
   starts with to the wrong end.  */

typedef int vnx4si __attribute__ ((vector_size (32)));

__attribute__ ((noipa)) vnx4si
odd (int a, int b, int c, int d)
{
  return (vnx4si) { a, 0, -3, 1, b, c, d, 1 };
}

__attribute__ ((noipa)) vnx4si
even (int a, int b, int c, int d)
{
  return (vnx4si) { 0, a, 1, -3, c, b, 1, d };
}

/* { dg-final { scan-assembler-not {\trev\tz} } } */
