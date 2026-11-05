/* PR ipa/127509 */
/* With -fPIC the weakref becomes a transparent alias of a.  Calls to a could
   use a local alias of it instead, but a doesn't have the weakref's noipa, so
   the calls through the weakref must not be redirected to that.  */
/* { dg-do run } */
/* { dg-require-alias "" } */
/* { dg-require-weak "" } */
/* { dg-require-effective-target fpic } */
/* { dg-options "-O2 -fPIC -fno-semantic-interposition" } */

int n;

__attribute__ ((noclone)) int
a (int v)
{
  n++;
  return v * 3 + 1;
}

static int w (int) __attribute__ ((weakref ("a"), noipa));

int
main (void)
{
  int x = w (6);
  if (__builtin_constant_p (x) || x != 19)
    __builtin_abort ();
  return 0;
}
