/* { dg-do run { target int32 } } */
/* { dg-options "-fsanitize=signed-integer-overflow" } */

/* The product overflows, which has to be reported.  Dropping the two negations
   and multiplying in the unsigned type of the second one would hide it.  */

__attribute__ ((noipa)) int
mul (int a, unsigned int b)
{
  return -a * (int) -b;
}

int
main (void)
{
  mul (-3, 0xc0000000);
  return 0;
}

/* { dg-output "signed integer overflow: 3 \\* 1073741824 cannot be represented in type 'int'" } */
