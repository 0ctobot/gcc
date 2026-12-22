extern void f (void);
extern int g (int);

__attribute__ ((noinline, noclone)) void
z (int x)
{
  __builtin_exit (x - 7);
}

void
h (int x)
{
}

int
main (void)
{
  if (g (0))
    __builtin_abort ();
  f ();
  return 1;
}
