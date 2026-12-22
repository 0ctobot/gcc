/* A comparison of 32-bit values in 64-bit lanes also sets the predicate bits of
   the upper halves.  They don't belong to any lane and must not make it look as
   if a comparison was true.  */
/* { dg-do run } */
/* { dg-require-effective-target aarch64_sve_hw } */
/* { dg-options "-O3 -march=armv8.2-a+sve" } */

unsigned long last, val[1024];
unsigned key[1024];

__attribute__ ((noipa)) void
find_last (unsigned x, int n)
{
  for (int i = 0; i < n; i++)
    if (key[i] <= x)
      last = val[i];
}

int
main (void)
{
  for (int i = 0; i < 1024; i++)
    {
      key[i] = 100 + i;
      val[i] = 1000 + i;
    }

  last = 42;
  find_last (7, 1000);
  if (last != 42)
    __builtin_abort ();

  key[500] = 3;
  find_last (7, 1000);
  if (last != 1500)
    __builtin_abort ();
  return 0;
}
