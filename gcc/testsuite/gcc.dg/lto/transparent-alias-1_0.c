/* { dg-lto-do run } */
/* { dg-lto-options { { -O2 -flto } } } */
/* { dg-require-weak "" } */
/* { dg-require-alias "" } */

/* The declarations of z in this file and the next one don't merge with the
   definition since it lacks noreturn.  They merge with each other, though, so
   the weakref in the next file goes to the declaration here, which ends up as a
   transparent alias of the definition.  The weakref has to be an alias of the
   definition as well.  */

extern void z (int) __attribute__ ((noreturn));

void
f (void)
{
  z (7);
}
