/* PR rtl-optimization/129599 */
/* { dg-do compile } */
/* { dg-options "-O2" } */

/* The address of the memory operand is in the register of the early clobbered
   output, so it needs another register.  The asm still has to access the
   memory it was given and not a copy of its value on the stack.  */

struct S { long long a[8]; };

long long
f1 (long long *p)
{
  register long long v asm ("x0");
  asm ("ldr\t%[v], %[p]" : [v] "=&r" (v) : [p] "m" (*p));
  return v;
}

long long
f2 (long long *p)
{
  register long long v asm ("x0");
  asm ("ldxr\t%[v], %[p]" : [v] "=&r" (v) : [p] "Q" (*p));
  return v;
}

long long
f3 (struct S *p)
{
  register long long v asm ("x0");
  asm ("ldxr\t%[v], %[p]" : [v] "=&r" (v) : [p] "Q" (*p));
  return v;
}

/* { dg-final { scan-assembler-times {\tldr\tx0, \[x[0-9]+\]} 1 } } */
/* { dg-final { scan-assembler-times {\tldxr\tx0, \[x[0-9]+\]} 2 } } */
/* { dg-final { scan-assembler-not {\[sp} } } */
