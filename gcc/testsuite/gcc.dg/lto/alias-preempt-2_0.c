/* A weak alias of an ifunc symbol that a definition outside the IR preempts no
   longer denotes the ifunc symbol, which is still output.  */
/* { dg-lto-do run } */
/* { dg-lto-options { { -O2 -flto } { -O0 -flto } } } */
/* { dg-require-ifunc "" } */
/* { dg-require-alias "" } */
/* { dg-require-weak-override "" } */
/* { dg-require-linker-plugin "" } */
/* { dg-extra-ld-options "-fuse-linker-plugin" } */

static int
impl (void)
{
  return 1;
}

static void *
resolve (void)
{
  return impl;
}

int f (void) __attribute__ ((ifunc ("resolve")));
int g (void) __attribute__ ((weak, alias ("f")));

int
main (void)
{
  if (f () != 1 || g () != 2)
    __builtin_abort ();
  return 0;
}
