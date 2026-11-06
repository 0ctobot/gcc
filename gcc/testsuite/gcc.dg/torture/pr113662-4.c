/* PR tree-optimization/113662 */
/* The stores go to B through an integer sum of an address in A and an offset.
   An induction variable for that sum has the address of A in it, but it must
   not become the base of the load from A, since the load and the stores would
   then share a base that only points to A.  */
/* { dg-do run } */

typedef __UINTPTR_TYPE__ uintptr_t;

struct s { int x, y, z; };

__attribute__ ((noipa)) int
f1 (int n)
{
  struct s a[8], b[8];

  for (int i = 0; i < 8; i++)
    {
      a[i].x = i;
      a[i].y = i + 1;
      a[i].z = i + 2;
      b[i].x = b[i].y = b[i].z = 0;
    }

  uintptr_t d = (uintptr_t) b - (uintptr_t) a;
  b[2].x = 1;
  for (int i = 0; i < n; i++)
    {
      int t = a[i].x;
      *(int *) ((uintptr_t) &a[i].y + d) = i;
      *(int *) ((uintptr_t) &a[i].z + d) = i;
      *(int *) ((uintptr_t) &a[i].x + d) = t + 7;
    }
  return b[2].x;
}

/* The same with a store that isn't a memory reference of the loop.  */

__attribute__ ((noipa)) int
f2 (int n, unsigned long size)
{
  struct s a[8], b[8];
  int sum = 0;

  for (int i = 0; i < 8; i++)
    {
      a[i].x = i;
      a[i].y = i + 1;
      a[i].z = i + 2;
      b[i].x = b[i].y = b[i].z = 0;
    }

  uintptr_t d = (uintptr_t) b - (uintptr_t) a;
  b[2].x = 1;
  for (int i = 0; i < n; i++)
    {
      sum += a[i].x;
      __builtin_memset ((void *) ((uintptr_t) &a[i] + d), 0, size);
      *(int *) ((uintptr_t) &a[i].z + d) = i;
      *(int *) ((uintptr_t) &a[i].y + d) = i;
    }
  return b[2].x + sum;
}

int
main (void)
{
  if (f1 (8) != 9 || f2 (8, sizeof (int)) != 28)
    __builtin_abort ();
  return 0;
}
