/* The initializer of an automatic object can be a constant in memory that holds
   data for a flexible array member.  The data isn't copied, but it takes up
   space in front of the constants that follow.  */
/* { dg-do run { target c++11 } } */
/* { dg-additional-options "-fsection-anchors" { target section_anchors } } */

struct S { int a; int pad[9]; int b[]; };

constexpr S s1 = { 1, { 2, 3, 4, 5, 6, 7, 8, 9, 10 }, { 101, 102, 103 } };
constexpr S s2 = { 11, { 12, 13, 14, 15, 16, 17, 18, 19, 20 }, { 104 } };
constexpr S s3 = { 21, { 22, 23, 24, 25, 26, 27, 28, 29, 30 }, { 105, 106 } };

__attribute__ ((noipa)) void
check (const S *s, int first)
{
  if (s->a != first)
    __builtin_abort ();
  for (int i = 0; i < 9; i++)
    if (s->pad[i] != first + 1 + i)
      __builtin_abort ();
}

__attribute__ ((noipa)) void
copy_objects (void)
{
  S x = s1;
  S y = s2;
  S z = s3;
  check (&x, 1);
  check (&y, 11);
  check (&z, 21);
}

__attribute__ ((noipa)) void
copy_into_arrays (void)
{
  S x[1] = { s3 };
  S y[1] = { s1 };
  S z = s2;
  check (x, 21);
  check (y, 1);
  check (&z, 11);
}

int
main (void)
{
  copy_objects ();
  copy_into_arrays ();
}
