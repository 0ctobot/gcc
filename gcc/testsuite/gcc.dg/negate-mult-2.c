/* { dg-do compile } */
/* { dg-options "-O2 -fstrict-overflow -fdump-tree-optimized" } */

/* (int) -b can only be the lowest number if b is.  Multiplying that by a
   constant other than 1 overflows, so the product can stay signed when the
   negation moves to the constant.  The multiplications and the division fold
   away then.  */

int
f1 (unsigned int b)
{
  return (int) -b * 8 / 8;
}

int
f2 (unsigned int b)
{
  return (int) -b * 5 < 0;
}

int
f3 (unsigned int b)
{
  return (int) -b * 12 == 24;
}

/* { dg-final { scan-tree-dump-not " \\* " "optimized" } } */
/* { dg-final { scan-tree-dump-not { /(\[ex\])? } "optimized" } } */
