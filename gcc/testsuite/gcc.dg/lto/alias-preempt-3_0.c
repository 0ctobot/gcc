/* A definition outside the IR preempts a weak alias in a shared library, where
   the alias target can still be interposed.  */
/* { dg-lto-do link } */
/* { dg-lto-options { { -O2 -fPIC -shared -flto } { -O0 -fPIC -shared -flto } } } */
/* { dg-require-effective-target fpic } */
/* { dg-require-effective-target shared } */
/* { dg-require-alias "" } */
/* { dg-require-weak-override "" } */
/* { dg-require-linker-plugin "" } */
/* { dg-extra-ld-options "-fuse-linker-plugin" } */

int v = 1;
extern int w __attribute__ ((weak, alias ("v")));

int
f (void)
{
  return 1;
}

int g (void) __attribute__ ((weak, alias ("f")));

int
call (void)
{
  return f () * 10 + g ();
}

int
access (void)
{
  v = 3;
  w = 4;
  return v * 10 + w;
}
