/* { dg-do run } */
/* { dg-options "-O2 -fipa-pta" } */

/* The inner call of nested stores to X of the outer call through a pointer in
   the frame of test, which nested only reaches through its own static chain.
   IPA PTA has to follow the static chain to see that X can belong to another
   activation.  Otherwise the store is deleted as dead at function exit.  */

volatile int depth = 1;

__attribute__ ((noinline, noclone)) static int *
hide (int *p, int n)
{
  return p + (n >> 20);
}

__attribute__ ((noinline, noclone)) static int
test (void)
{
  struct { int *p; } frame = { 0 };

  __attribute__ ((noinline, noclone)) int
  nested (int n)
  {
    int x = 0;

    if (n == 0)
      {
	*frame.p = 7;
	return 0;
      }
    frame.p = hide (&x, n);
    nested (n - 1);
    return x;
  }

  return nested (depth);
}

int
main (void)
{
  if (test () != 7)
    __builtin_abort ();
  return 0;
}
