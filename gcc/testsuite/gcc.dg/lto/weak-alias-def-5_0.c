/* { dg-lto-do run } */
/* { dg-require-weak "" } */
/* { dg-require-alias "" } */
/* { dg-lto-options { { -O2 -flto } } } */

/* The file with the call declares ffs without treating it as a builtin, so its
   declaration isn't merged with the one here and becomes a transparent alias
   of it.  The weak definition gets a symbol of its own because of the alias,
   which must not make the call run it instead of the definition that overrides
   it.  */

__attribute__ ((weak)) int
ffs (int x)
{
  return 100 + (x == 0);
}

int weak_ffs (int) __attribute__ ((alias ("ffs")));

extern int use (int);

int
main (void)
{
  volatile int x = 8;
  if (use (x) != 7 || weak_ffs (x) != 100)
    __builtin_abort ();
  return 0;
}
