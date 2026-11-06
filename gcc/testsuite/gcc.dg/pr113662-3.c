/* PR tree-optimization/113662 */
/* The inner loop starts at an integer that IVOPTS computed from the address of
   a[i].z.  This integer still points into A, so it must not keep the outer
   loop from basing its references on the variable that steps through A.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fno-tree-vectorize -fdump-tree-ivopts" } */

struct s { int x, y, z[6]; };

int
f (struct s *a, int n, int k)
{
  int sum = 0;

  for (int i = 0; i < n; i++)
    {
      a[i].x = sum;
      for (int j = 0; j < 6; j++)
	sum += a[i].z[j];
      a[i].y = sum;
      a[i].z[k] = 0;
    }
  return sum;
}

/* { dg-final { scan-tree-dump {MEM\[\(int \*\)[^\n]* \+ -?[0-9]+B\] = sum} "ivopts" { target aarch64*-*-* i?86-*-* x86_64-*-* } } } */
