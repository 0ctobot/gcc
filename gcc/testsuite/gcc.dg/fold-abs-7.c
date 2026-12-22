/* { dg-do compile } */
/* { dg-options "-O2 -fno-wrapv -fdump-tree-original" } */

/* The absolute value can't be negative if signed overflow is undefined, so
   the comparison is a range check of X.  */

int
in_range (int x)
{
  return __builtin_abs (x) <= 100;
}

/* { dg-final { scan-tree-dump-not "ABS" "original" } } */
/* { dg-final { scan-tree-dump "<= 200" "original" } } */
