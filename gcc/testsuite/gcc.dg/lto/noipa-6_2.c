int
z (int x)
{
  return x + 205;
}

int
h (int x)
{
  return x;
}

extern int f (void), g (void);

int
main (void)
{
  if (f () != 212 || g () != 206)
    __builtin_abort ();
  return 0;
}
