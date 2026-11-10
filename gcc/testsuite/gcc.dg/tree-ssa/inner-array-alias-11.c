/* Different members of two elements of one array don't overlap, whichever
   elements they are, even if the array has no bound or is declared with a
   single element.  The first store can therefore be forwarded to the load.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fno-strict-aliasing -fdump-tree-fre1" } */

struct pair { int x, y; };
extern struct pair extern_array[];
struct flex { int n; struct pair e[]; };
struct one { int n; struct pair e[1]; };

int
f1 (int i, int j)
{
  extern_array[i].x = 1;
  extern_array[j].y = 2;
  return extern_array[i].x;
}

int
f2 (struct pair (*p)[], int i, int j)
{
  (*p)[i].x = 1;
  (*p)[j].y = 2;
  return (*p)[i].x;
}

int
f3 (struct flex *p, int i, int j)
{
  p->e[i].x = 1;
  p->e[j].y = 2;
  return p->e[i].x;
}

int
f4 (struct one *p, int i, int j)
{
  p->e[i].x = 1;
  p->e[j].y = 2;
  return p->e[i].x;
}

/* { dg-final { scan-tree-dump-times "return 1;" 4 "fre1" } } */
