/* { dg-do compile } */
/* { dg-options "-O3 -fno-tree-loop-distribution -fdump-tree-ifcvt" } */

/* A store to a global that isn't readonly can't trap, but writing back its old
   value when C[I] is zero can still undo a store by another thread.  */

struct { int always, sometimes; } g;
struct { int b[4], v[4]; } h;

void
member (const int *c, int n)
{
  for (int i = 0; i < n; i++)
    {
      g.always = i;
      if (c[i])
	g.sometimes = c[i];
    }
}

void
constant_index (const int *c, int n)
{
  for (int i = 0; i < n; i++)
    {
      h.b[0] = i;
      if (c[i])
	h.v[1] = c[i];
    }
}

/* { dg-final { scan-tree-dump-not "sometimes = _ifc_" "ifcvt" } } */
/* { dg-final { scan-tree-dump-not "v\\\[1\\\] = _ifc_" "ifcvt" } } */
