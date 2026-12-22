/* { dg-do run { target int32plus } } */
/* { dg-additional-options "-fstrict-overflow" } */

/* -a * (int) -b can't become a * (int) b, since b can be the lowest number.  The
   new product overflows for a == -1 then, but the original doesn't.  */

#define NI __attribute__ ((noipa))
#define INT_MIN (-__INT_MAX__ - 1)

NI int
second (int a, unsigned int b, int *p)
{
  *p = -a * (int) b;
  int ret = -a * (int) -b;
  return ret < 0;
}

NI int
first (int a, unsigned int b, int *p)
{
  *p = (int) b * -a;
  int ret = (int) -b * -a;
  return ret < 0;
}

int
main (void)
{
  int x;
  if (!second (-1, INT_MIN, &x) || x != INT_MIN
      || !first (-1, INT_MIN, &x) || x != INT_MIN
      || second (-1, 5, &x) != 1 || x != 5
      || first (-1, -5, &x) != 0 || x != -5)
    __builtin_abort ();
  return 0;
}
