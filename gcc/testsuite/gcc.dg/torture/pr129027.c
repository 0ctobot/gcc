/* PR tree-optimization/129027 */
/* { dg-do run } */

/* A subscript I + C with a negative I is within the array although the
   address of element I isn't within the object.  */

#define NOIPA __attribute__ ((noipa))

struct S { int a[4]; } s;
struct T { int h; short a[8]; } t;
struct U { long h; struct { int x, y; } a[4]; } u;
int v[4][4];

NOIPA int
index_long (struct S *q, long i)
{
  s.a[0] = 1;
  q->a[i + 1] += q->a[i + 2];
  return s.a[0];
}

NOIPA int
index_int (struct S *q, int i)
{
  q->a[i + 2] += q->a[i + 3] + q->a[i + 4];
  s.a[0]++;
  q->a[i + 2]++;
  return s.a[0];
}

NOIPA int
index_unsigned (struct S *q, unsigned long i)
{
  s.a[0] = 1;
  q->a[i + 1] = q->a[i + 2] - q->a[i + 3];
  return s.a[0];
}

NOIPA int
after_member (struct T *q, long i)
{
  t.a[0] = 1;
  t.h = 5;
  q->a[i + 5] = q->a[i + 6] + q->a[i + 7];
  return t.a[0] + t.h;
}

NOIPA int
array_of_structs (struct U *q, long i)
{
  u.a[0].y = 1;
  q->a[i + 3].y += q->a[i + 4].y + q->a[i + 5].y;
  return u.a[0].y;
}

NOIPA int
two_dimensions (int (*q)[4], long i, long j)
{
  v[0][0] = 1;
  q[i][j + 1] += q[i][j + 2] + q[i][j + 3];
  return v[0][0];
}

NOIPA int
store_after_load (struct S *q, long i)
{
  int r = q->a[i + 3] + q->a[i + 4];
  s.a[0] = 7;
  r += q->a[i + 3];
  return r;
}

int
main (void)
{
  s.a[1] = 2;
  if (index_long (&s, -1) != 3)
    __builtin_abort ();

  s.a[0] = 1, s.a[1] = 2, s.a[2] = 3;
  if (index_int (&s, -2) != 8)
    __builtin_abort ();

  s.a[1] = 9, s.a[2] = 4;
  if (index_unsigned (&s, -1UL) != 5)
    __builtin_abort ();

  t.a[1] = 3, t.a[2] = 4;
  if (after_member (&t, -5) != 12)
    __builtin_abort ();

  u.a[1].y = 2, u.a[2].y = 3;
  if (array_of_structs (&u, -3) != 6)
    __builtin_abort ();

  v[0][1] = 2, v[0][2] = 3;
  if (two_dimensions (v, 0, -1) != 6)
    __builtin_abort ();

  s.a[0] = 1, s.a[1] = 2;
  if (store_after_load (&s, -3) != 10)
    __builtin_abort ();

  return 0;
}
