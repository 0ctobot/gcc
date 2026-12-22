/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-optimized" } */

/* The load from *p stays volatile when it's rewritten to load an int into v,
   so it isn't moved out of the loop.  */

struct wrap { int i; };

int
poll (const volatile struct wrap *p)
{
  int v;
  do
    *(struct wrap *) &v = *p;
  while (!v);
  return v;
}

/* { dg-final { scan-tree-dump "={v}" "optimized" } } */
