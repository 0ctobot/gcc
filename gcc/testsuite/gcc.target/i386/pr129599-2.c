/* PR rtl-optimization/129599 */
/* { dg-do run { target lp64 } } */
/* { dg-options "-O2 -fno-omit-frame-pointer" } */

/* The early clobbered output is in the register that P is passed in, and all of
   the memory operands use P.  Two other registers have to be enough for
   them.  */

struct S { unsigned long r[8]; };

__attribute__ ((noipa)) unsigned long
sum (struct S *p)
{
  register unsigned long v asm ("rdi");
  asm ("xorl\t%k0, %k0\n\t"
       "addq\t%1, %0\n\taddq\t%2, %0\n\taddq\t%3, %0\n\taddq\t%4, %0\n\t"
       "addq\t%5, %0\n\taddq\t%6, %0\n\taddq\t%7, %0\n\taddq\t%8, %0"
       : "=&r" (v)
       : "m" (p->r[0]), "m" (p->r[1]), "m" (p->r[2]), "m" (p->r[3]),
	 "m" (p->r[4]), "m" (p->r[5]), "m" (p->r[6]), "m" (p->r[7])
       : "rax", "rcx", "rdx", "rsi", "r8", "r9", "r10", "r11", "cc");
  return v;
}

int
main (void)
{
  struct S s = { { 1, 20, 300, 4000, 50000, 600000, 7000000, 80000000 } };

  if (sum (&s) != 87654321)
    __builtin_abort ();
  return 0;
}
