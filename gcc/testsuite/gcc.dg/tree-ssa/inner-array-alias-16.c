/* An index into a [1] array can't load anything but the array's only element
   if the array is the whole variable or if nothing in the variable follows
   it.  In the same way, an index into a flexible array at the end of a variable
   can't load anything but the elements in the variable's initializer.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fno-strict-aliasing -fdump-tree-optimized" } */

static const struct { int a, b; } whole[1] = { { 3, 40 } };
static const struct { int n; int d[1]; } last = { 1, { 41 } };
static const struct { int n; struct { int m; int d[1]; } in; } nested
  = { 1, { 5, { 42 } } };
static const struct { int n; int d[]; } flex = { 1, { 2, 3, 4 } };
static const union { int n; int d[]; } flex_union = { .d = { 5, 6 } };

int
f1 (int i)
{
  return whole[i].b;
}

int
f2 (int i)
{
  return last.d[i];
}

int
f3 (int i)
{
  return nested.in.d[i];
}

int
f4 (int i)
{
  return flex.d[i] > 10;
}

int
f5 (int i)
{
  return flex_union.d[i] > 10;
}

/* { dg-final { scan-tree-dump "return 40;" "optimized" } } */
/* { dg-final { scan-tree-dump "return 41;" "optimized" } } */
/* { dg-final { scan-tree-dump "return 42;" "optimized" } } */
/* { dg-final { scan-tree-dump-times "return 0;" 2 "optimized" } } */
