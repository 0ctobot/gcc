/* PR middle-end/129157 */
/* { dg-do run } */
/* { dg-require-effective-target int32plus } */
/* { dg-additional-options "-fwrapv" } */

#define noipa __attribute__ ((noipa))

/* The negation of INT_MIN / 1 wraps, so it can't be moved into the inner
   division.  */

noipa int
f1 (int x)
{
  return -((-__INT_MAX__ - 1) / x) / 2;
}

noipa int
f2 (int x)
{
  return -((-__INT_MAX__ - 1) / x) / 4;
}

int
main (void)
{
  if (f1 (1) != (-__INT_MAX__ - 1) / 2 || f1 (2) != (__INT_MAX__ / 2 + 1) / 2)
    __builtin_abort ();
  if (f2 (1) != (-__INT_MAX__ - 1) / 4 || f2 (-2) != -(__INT_MAX__ / 2 + 1) / 4)
    __builtin_abort ();
  return 0;
}
