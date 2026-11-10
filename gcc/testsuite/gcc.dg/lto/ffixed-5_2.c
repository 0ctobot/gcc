/* { dg-options "-ffixed-x19" } */

__attribute__ ((noipa)) int
fixed (int a)
{
  return a + 2;
}
