/* { dg-do compile } */
/* { dg-options "-O2 -mgeneral-regs-only -fdump-tree-optimized" } */

/* A popcount takes a sequence of instructions in the general registers, so
   don't compute one after a loop that has to stay anyway and can count its
   iterations with a single addition.  */

#pragma GCC target "+nocssc"

/* The loop stores.  */

int
store (unsigned long x, int *p)
{
  int n = 0;
  while (x)
    {
      p[n++] = __builtin_ctzl (x);
      x &= x - 1;
    }
  return n;
}

int
store32 (unsigned int x, unsigned int *p)
{
  int n = 0;
  while (x)
    {
      *p++ = x;
      x &= x - 1;
      n++;
    }
  return n;
}

/* The loop calls a function.  */

void bar (int);

int
call (unsigned long x)
{
  int n = 0;
  while (x)
    {
      bar (__builtin_ctzl (x));
      x &= x - 1;
      n++;
    }
  return n;
}

/* The loop reads a volatile variable.  */

int
read (unsigned long x, volatile int *p)
{
  int n = 0;
  while (x)
    {
      *p;
      x &= x - 1;
      n++;
    }
  return n;
}

/* The loop has an asm statement that doesn't clobber memory.  */

int
asm_volatile (unsigned long x)
{
  int n = 0;
  while (x)
    {
      asm volatile ("// %0" : : "r" (x));
      x &= x - 1;
      n++;
    }
  return n;
}

/* The loop computes another value that's used after it.  */

int
sum (unsigned long x, const int *p, int *count)
{
  int n = 0, s = 0;
  while (x)
    {
      s += p[__builtin_ctzl (x)];
      x &= x - 1;
      n++;
    }
  *count = n;
  return s;
}

/* { dg-final { scan-tree-dump-not "POPCOUNT" "optimized" } } */
/* { dg-final { scan-tree-dump-not "__builtin_popcount" "optimized" } } */
/* { dg-final { scan-assembler-not {\tmul\t} } } */
