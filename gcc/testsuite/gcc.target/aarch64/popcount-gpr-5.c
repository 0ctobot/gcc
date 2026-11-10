/* { dg-do compile } */
/* { dg-options "-O2 -mgeneral-regs-only -fdump-tree-optimized" } */

/* A loop that only counts bits is replaced by a popcount even if that takes
   a sequence of instructions, since the loop goes away.  */

#pragma GCC target "+nocssc"

int
count64 (unsigned long x)
{
  int n = 0;
  while (x)
    {
      x &= x - 1;
      n++;
    }
  return n;
}

int
count32 (unsigned int x)
{
  int n = 0;
  while (x)
    {
      x &= x - 1;
      n++;
    }
  return n;
}

void
count_store (unsigned long x, int *p)
{
  int n = 0;
  while (x)
    {
      x &= x - 1;
      n++;
    }
  *p = n;
}

/* { dg-final { scan-tree-dump-times {\.POPCOUNT|__builtin_popcount} 3 "optimized" } } */
/* { dg-final { scan-tree-dump-not "goto" "optimized" } } */
