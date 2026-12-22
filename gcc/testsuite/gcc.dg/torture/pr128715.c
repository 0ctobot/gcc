/* PR tree-optimization/128715 */
/* { dg-do run } */

/* The blocks with the two loads are equal except for the restrict info of the
   loads.  Only the one that doesn't use the restrict pointer is executed, and
   the store it depends on must stay when the blocks are merged.  */

#define noipa __attribute__ ((noipa))

struct S { int i; int a[4]; };

int zero, one = 1;
int m;
struct S s;

static inline int
g1 (int *restrict a, int *b, int *z, int k, int k2)
{
  *b = 1;
  if (k)
    return *a + 7;
  if (k2)
    return *z + 7;
  return 0;
}

noipa int
f1 (int *p, int *q)
{
  int t = g1 (p, q, p, zero, one);
  *q = 2;
  return t;
}

/* Likewise with the blocks the other way around.  */

static inline int
g2 (int *restrict a, int *b, int *z, int k, int k2)
{
  *b = 1;
  if (k)
    return *z + 7;
  if (k2)
    return *a + 7;
  return 0;
}

noipa int
f2 (int *p, int *q)
{
  int t = g2 (p, q, p, one, zero);
  *q = 2;
  return t;
}

/* Two loads through component and array references.  */

static inline int
g3 (struct S *restrict a, struct S *b, struct S *z, int j, int k, int k2)
{
  b->i = 1;
  b->a[j] = 3;
  if (k)
    return a->i * a->a[j];
  if (k2)
    return z->i * z->a[j];
  return 0;
}

noipa int
f3 (struct S *p, struct S *q, int j)
{
  int t = g3 (p, q, p, j, zero, one);
  q->i = 2;
  q->a[j] = 4;
  return t;
}

/* Two different restrict pointers.  */

static inline int
g4 (int *restrict a, int *restrict c, int *b, int *z, int k, int k2, int k3)
{
  *b = 1;
  if (k)
    return *a + 7;
  if (k2)
    return *c + 7;
  if (k3)
    return *z + 7;
  return 0;
}

noipa int
f4 (int *p, int *q)
{
  int t = g4 (p, p, q, p, zero, zero, one);
  *q = 2;
  return t;
}

int
main (void)
{
  m = 5;
  if (f1 (&m, &m) != 8 || m != 2)
    __builtin_abort ();
  m = 5;
  if (f2 (&m, &m) != 8 || m != 2)
    __builtin_abort ();
  if (f3 (&s, &s, 2) != 3 || s.i != 2 || s.a[2] != 4)
    __builtin_abort ();
  m = 5;
  if (f4 (&m, &m) != 8 || m != 2)
    __builtin_abort ();
  return 0;
}
