/* PR rtl-optimization/128427 */
/* { dg-do run } */

/* Like pr128427-1.c, but with a load that can fault.  The compiler finds out
   that check has no side effects except that it might not return.  */

extern void exit (int);
extern void abort (void);

volatile int sink;

__attribute__((noinline)) int
check (int *p)
{
  if (!p)
    exit (0);
  return *p > 5;
}

__attribute__((noipa)) void
g (void)
{
  sink++;
}

__attribute__((noipa)) int
f (int *p, int *q, int c)
{
  int r;
  if (c)
    goto other;
  if (check (q))
    {
      r = *p;
      g ();
      return r - 1;
    }
other:
  r = *p;
  g ();
  return r * 3;
}

int
main ()
{
  int a = 7, b = 1;
  if (f (&a, &a, 0) != 6 || f (&a, &b, 0) != 21 || f (&a, &a, 1) != 21)
    abort ();
  f (0, 0, 0);
  abort ();
}
