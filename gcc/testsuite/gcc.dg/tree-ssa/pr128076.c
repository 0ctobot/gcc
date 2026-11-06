/* PR tree-optimization/128076 */
/* Vector arithmetic after the recursive call can't move above it if it could
   overflow there, since nothing makes it wrap.  A bitwise operation can.  */
/* { dg-do compile } */
/* { dg-require-effective-target vect_int } */
/* { dg-options "-O2 -fdump-tree-tailr1-details" } */

typedef int v4si __attribute__ ((vector_size (16)));

v4si
moved (int n, v4si a, v4si b)
{
  if (n == 0)
    return a;
  v4si rest = moved (n - 1, a, b);
  return rest + (a & b);
}

v4si
kept (int n, v4si a, v4si b)
{
  if (n == 0)
    return a;
  v4si rest = kept (n - 1, a, b);
  return rest + (a - b);
}

/* { dg-final { scan-tree-dump-times "Eliminated tail recursion" 1 "tailr1" } } */
/* { dg-final { scan-tree-dump {Eliminated tail recursion [^\n]*moved} "tailr1" } } */
