/* { dg-do run } */
/* { dg-additional-options "-Wno-aggressive-loop-optimizations" } */

/* DOM folds the exit test of the loop, which is never true.  It must not take
   the initial value of i for its value in later iterations.  */

int b[40];

__attribute__((noipa)) int
val (unsigned long long v)
{
  static int calls;
  if (++calls > 100)
    __builtin_abort ();
  if (v == 6)
    __builtin_exit (0);
  return v;
}

__attribute__((noipa)) void
f (void)
{
  unsigned i = 2;
  for (;;)
    {
      b[i] = val (i);
      if (i == 0)
	break;
      i++;
    }
}

int
main (void)
{
  f ();
  __builtin_abort ();
}
