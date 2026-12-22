/* { dg-do compile } */
/* { dg-options "-O3 -fdump-tree-ifcvt" } */

struct one { int a, b; };
struct two { int x, y; };

/* Only B is stored to on every iteration.  Storing to A on every iteration as
   well would write back its old value when C[I] is zero, which can undo a store
   to A by another thread.  */

void
store_b (struct one *restrict p, const int *restrict c, int n)
{
  for (int i = 0; i < n; i++)
    {
      p[i].b = 0;
      if (c[i])
	p[i].a = 1;
    }
}

/* Likewise for the bytes of P[I] other than the first one.  */

void
store_first_byte (int *restrict p, const int *restrict c, int n)
{
  for (int i = 0; i < n; i++)
    {
      if (c[i])
	p[i] = 1;
      *(char *) &p[i] = 0;
    }
}

/* Both X and Y are stored to on every iteration anyway.  */

void
store_both (struct two *restrict p, const int *restrict c, int n)
{
  for (int i = 0; i < n; i++)
    {
      p[i].x = 0;
      p[i].y = 5;
      if (c[i] > 3)
	{
	  p[i].x = c[i] + 3;
	  p[i].y = c[i] * 7;
	}
    }
}

/* { dg-final { scan-tree-dump-not "\\.a = _ifc_" "ifcvt" } } */
/* { dg-final { scan-tree-dump-not "\\*_\[0-9\]+ = _ifc_" "ifcvt" } } */
/* { dg-final { scan-tree-dump "\\.x = _ifc_" "ifcvt" } } */
/* { dg-final { scan-tree-dump "\\.y = _ifc_" "ifcvt" } } */
