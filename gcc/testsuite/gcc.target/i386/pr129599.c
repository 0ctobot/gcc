/* PR rtl-optimization/129599 */
/* { dg-do run { target lp64 } } */
/* { dg-options "-O2" } */

/* The address of the memory operand is in the register of the early clobbered
   output, so it needs another register.  The asm still has to access the
   memory it was given and not a copy of its value.  */

struct S { long a[8]; };

__attribute__((noipa)) long *
f1 (long *p)
{
  register long *v asm ("rdi");
  asm ("lea %[p], %[v]" : [v] "=&r" (v) : [p] "m" (*p));
  return v;
}

__attribute__((noipa)) long *
f2 (struct S *p)
{
  register long *v asm ("rdi");
  asm ("lea %[p], %[v]" : [v] "=&r" (v) : [p] "m" (*p));
  return v;
}

__attribute__((noipa)) long *
f3 (struct S *p, long i)
{
  register long *v asm ("rdi");
  asm ("lea %[p], %[v]" : [v] "=&r" (v) : [p] "m" (p->a[i + 1]));
  return v;
}

__attribute__((noipa)) int
f4 (struct S *p, struct S *q)
{
  register long *v asm ("rdi");
  register long *w asm ("rsi");
  asm ("lea %[p], %[v]\n\tlea %[q], %[w]"
       : [v] "=&r" (v), [w] "=&r" (w)
       : [p] "m" (*p), [q] "m" (*q));
  return v == p->a && w == q->a;
}

int
main (void)
{
  long x = 1;
  struct S s = { { 2 } }, t = { { 3 } };

  if (f1 (&x) != &x
      || f2 (&s) != s.a
      || f3 (&s, 2) != &s.a[3]
      || !f4 (&s, &t))
    __builtin_abort ();
  return 0;
}
