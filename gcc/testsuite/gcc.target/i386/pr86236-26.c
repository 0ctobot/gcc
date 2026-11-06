/* PR target/86236 */
/* { dg-do compile { target lp64 } } */
/* { dg-options "-O2 -fno-stack-clash-protection" } */

/* R11 is free here, so there's no need to save another register.  */

void g (void *, void *);
__attribute__ ((preserve_none)) int h (int, int);

__attribute__ ((preserve_none)) int
no_tail_call (int a, int n)
{
  char x[64] __attribute__ ((aligned (64)));
  g (x, __builtin_alloca (n));
  return x[1] + a;
}

__attribute__ ((preserve_none)) int
direct_tail_call (int a, int n)
{
  {
    char x[64] __attribute__ ((aligned (64)));
    g (x, __builtin_alloca (n));
  }
  return h (a, n);
}

/* { dg-final { scan-assembler-times "leaq\[ \t\]+\[0-9\]+\\(%rsp\\), %r11" 2 } } */
/* { dg-final { scan-assembler-not "%rbx" } } */
