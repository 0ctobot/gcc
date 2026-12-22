/* { dg-do run } */
/* { dg-additional-options "-ftrapv" } */

/* Only the inner multiplication is signed, and it can't overflow.  The product
   of both constants must not be multiplied in the signed type.  */

__attribute__((noipa)) unsigned
f (unsigned char p)
{
  return 8388605u * (p * 2);
}

int
main (void)
{
  if (f (255) != 8388605u * 510u || f (1) != 16777210u)
    __builtin_abort ();
  return 0;
}
