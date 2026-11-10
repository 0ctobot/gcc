/* { dg-do compile } */
/* { dg-options "-O2 -mgeneral-regs-only" } */

/* The test for at most one set bit should set the flags for the select
   directly, without counting the bits or materializing its result first.  */

#pragma GCC target "+nocssc"

unsigned int
le32 (unsigned int x, unsigned int a, unsigned int b)
{
  return __builtin_popcount (x) <= 1 ? a : b;
}

unsigned int
gt32 (unsigned int x, unsigned int a, unsigned int b)
{
  return __builtin_popcount (x) > 1 ? a : b;
}

unsigned int
lt32 (unsigned int x, unsigned int a, unsigned int b)
{
  return __builtin_popcount (x) < 2 ? a : b;
}

unsigned long long
le64 (unsigned long long x, unsigned long long a, unsigned long long b)
{
  return __builtin_popcountll (x) <= 1 ? a : b;
}

unsigned long long
gt64 (unsigned long long x, unsigned long long a, unsigned long long b)
{
  return __builtin_popcountll (x) > 1 ? a : b;
}

unsigned long long
both64 (unsigned long long x, int y, unsigned long long a,
	unsigned long long b)
{
  return __builtin_popcountll (x) <= 1 && y > 5 ? a : b;
}

/* { dg-final { scan-assembler-times {\ttst\tw[0-9]+, w[0-9]+\n} 3 } } */
/* { dg-final { scan-assembler-times {\ttst\tx[0-9]+, x[0-9]+\n} 3 } } */
/* { dg-final { scan-assembler-times {\tccmp\tw[0-9]+, 5, } 1 } } */
/* { dg-final { scan-assembler-times {\tcsel\t} 6 } } */
/* { dg-final { scan-assembler-not {\tcset\t} } } */
/* { dg-final { scan-assembler-not {\tcmp\t} } } */
/* { dg-final { scan-assembler-not {\tmul\t} } } */
