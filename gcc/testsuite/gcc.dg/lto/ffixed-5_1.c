/* { dg-options "-fcall-used-x19" } */

__attribute__ ((noipa)) int
used (int a)
{
  return a + 1;
}
