/* PR rtl-optimization/129599 */
/* { dg-do compile } */
/* { dg-options "-O2 -mabi=ilp32 -Wno-deprecated" } */

/* The addresses of both memory operands use the register of the early clobbered
   output, which stays a hard register there since ILP32 extends the pointer.
   Each of the two addresses needs another register.  */

struct S { long a[8]; };

long
f (struct S *p, long i)
{
  register long v asm ("x0");
  register long w asm ("x1");
  asm ("ldr\t%w0, %2\n\tldr\t%w1, %3"
       : "=&r" (v), "=&r" (w) : "m" (p->a[i]), "m" (p->a[i + 2]));
  return v * 100 + w;
}

/* { dg-final { scan-assembler-times {\tldr\tw[01], \[x[2-9]\]} 2 } } */
/* { dg-final { scan-assembler-not {\[sp} } } */
