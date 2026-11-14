/* { dg-options "-fno-builtin" } */

int ffs (int);

int
use (int x)
{
  return ffs (x);
}
