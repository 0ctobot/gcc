/* PR tree-optimization/113662 */
/* The store's address is the integer sum of an element's address in A and an
   offset that takes it out of A and into B.  An induction variable for the
   address of A's elements must not become the base of the store.  */
/* { dg-do run } */

typedef __UINTPTR_TYPE__ uintptr_t;

struct s { int x, y, z; };

__attribute__ ((noipa)) int
f (int n)
{
  struct s a[8], b[8];

  for (int i = 0; i < 8; i++)
    {
      a[i].x = i;
      a[i].y = i + 1;
      a[i].z = i + 2;
      b[i].x = 0;
    }

  uintptr_t d = (uintptr_t) b - (uintptr_t) a;
  b[1].x = 1;
  for (int i = 0; i < n; i++)
    *(int *) ((uintptr_t) &a[i].x + d) = a[i].x + a[i].y + a[i].z + 5;
  return b[1].x;
}

int
main (void)
{
  if (f (8) != 11)
    __builtin_abort ();
  return 0;
}
