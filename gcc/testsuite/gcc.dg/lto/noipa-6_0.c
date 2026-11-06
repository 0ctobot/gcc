/* { dg-lto-do run } */
/* { dg-lto-options { { -O2 -flto } } } */
/* { dg-require-weak "" } */
/* { dg-require-alias "" } */

/* This is transparent-alias-1 with noipa, which the definition of z doesn't
   have.  The weakref in the next file has to be resolved to the definition.  */

extern int z (int) __attribute__ ((noipa));

int
f (void)
{
  return z (7);
}
