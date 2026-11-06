/* PR target/86236 */
/* { dg-do run { target lp64 } } */
/* { dg-options "-O2 -fno-stack-clash-protection" } */

/* All registers that this preserve_none function could save hold an argument
   of the direct tail call or a global register variable.  R11 is still free,
   since the target of the call doesn't need a register.  */

register long var __asm__ ("rbx");
int bad;

__attribute__ ((noipa)) void
use (void *p, int a, int b, int c, int d, int e, int f, int g)
{
  if ((unsigned long) p % 64 || a + b + c + d + e + f + g != 28)
    bad = 1;
  __asm__ volatile ("" : : : "rax", "rcx", "rdx", "rsi", "rdi", "r8", "r9",
		    "r10", "r11");
}

__attribute__ ((noipa, preserve_none)) long
callee (long a, long b, long c, long d)
{
  return a + 10 * b + 100 * c + 1000 * d;
}

__attribute__ ((noipa, preserve_none)) long
caller (long a, long b, long c, long d)
{
  {
    char x[64] __attribute__ ((aligned (64)));
    use (x, 1, 2, 3, 4, 5, 6, 7);
  }
  return callee (a, b, c, d);
}

int
main (void)
{
  long saved = var;
  var = 42;
  long ret = caller (1, 2, 3, 4);
  int ok = ret == 4321 && !bad && var == 42;
  var = saved;
  if (!ok)
    __builtin_abort ();
  return 0;
}
