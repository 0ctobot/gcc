/* { dg-do run { target { i?86-*-* x86_64-*-* aarch64*-*-* } } } */

/* An asm with a "memory" clobber can read memory that isn't among its
   operands.  Its copies in an unrolled loop used to be taken for equal, which
   left only one of them in each iteration.  */

#ifdef __aarch64__
#define READ(VAL, PTR)							\
  __asm__ ("ldr\t%w0, [%1]" : "=r" (VAL) : "r" (PTR) : "memory")
#define INC(VAL, PTR)							\
  __asm__ ("ldr\t%w0, [%1]\n\tadd\t%w0, %w0, 1\n\tstr\t%w0, [%1]"	\
	   : "=&r" (VAL) : "r" (PTR) : "memory")
#else
#define READ(VAL, PTR)							\
  __asm__ ("movl\t(%1), %0" : "=r" (VAL) : "r" (PTR) : "memory")
#define INC(VAL, PTR)							\
  __asm__ ("movl\t(%1), %0\n\taddl\t$1, %0\n\tmovl\t%0, (%1)"		\
	   : "=&r" (VAL) : "r" (PTR) : "memory", "cc")
#endif

/* The asm changes the memory itself.  */
__attribute__((noipa)) int
sum_inc (int *p, unsigned long n)
{
  int sum = 0, val;

#pragma GCC unroll 2
  do
    {
      INC (val, p);
      sum += val;
    }
  while (--n);
  return sum;
}

/* The loop changes the memory between two of the asms.  */
__attribute__((noipa)) int
sum_read (int *p, unsigned long n)
{
  int sum = 0, val;

#pragma GCC unroll 4
  do
    {
      *p += 1;
      READ (val, p);
      sum += val;
    }
  while (--n);
  return sum;
}

int
main (void)
{
  int mem = 0;

  if (sum_inc (&mem, 40) != 820 || mem != 40)
    __builtin_abort ();
  mem = 0;
  if (sum_read (&mem, 40) != 820 || mem != 40)
    __builtin_abort ();
  return 0;
}
