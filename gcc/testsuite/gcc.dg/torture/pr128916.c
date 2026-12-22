/* PR tree-optimization/128916 */
/* { dg-do run } */

/* Assumptions that compare a pointer with the address of a local variable,
   which the pointer does point to.  Nothing is known about C then.  */

#define noipa __attribute__ ((noipa))

struct S { char *p; char buf[16]; };

noipa int
f1 (int c, int *p)
{
  int x = 7;
  int *q = p ? p : &x;
  __attribute__ ((assume (c > 5 || q == &x)));
  return (c > 5) * 10 + *q;
}

noipa int
f2 (int c, int *p)
{
  int x = 7;
  int *q = p ? p : &x;
  __attribute__ ((assume (!(&x != q && c <= 5))));
  return (c > 5) * 10 + *q;
}

/* A parameter.  */

noipa int
f3 (int c, int x, int *p)
{
  int *q = p ? p : &x;
  __attribute__ ((assume (c > 5 || q == &x)));
  return (c > 5) * 10 + *q;
}

/* An array element.  */

noipa int
f4 (int c, int i, int *p)
{
  int a[4] = { 1, 2, 3, 4 };
  int *q = p ? p : &a[i];
  __attribute__ ((assume (c > 5 || q == &a[i])));
  return (c > 5) * 10 + *q;
}

/* A pointer in a structure to another member of it.  */

noipa int
f5 (int c, char *p)
{
  struct S s;
  s.p = p ? p : s.buf;
  s.buf[0] = 3;
  __attribute__ ((assume (c > 5 || s.p == s.buf)));
  return (c > 5) * 10 + s.p[0];
}

int
main (void)
{
  int y = 6;
  char z = 4;
  if (f1 (0, 0) != 7 || f1 (6, 0) != 17 || f1 (6, &y) != 16)
    __builtin_abort ();
  if (f2 (0, 0) != 7 || f2 (6, 0) != 17 || f2 (6, &y) != 16)
    __builtin_abort ();
  if (f3 (0, 7, 0) != 7 || f3 (6, 7, 0) != 17 || f3 (6, 7, &y) != 16)
    __builtin_abort ();
  if (f4 (0, 2, 0) != 3 || f4 (6, 2, 0) != 13 || f4 (6, 2, &y) != 16)
    __builtin_abort ();
  if (f5 (0, 0) != 3 || f5 (6, 0) != 13 || f5 (6, &z) != 14)
    __builtin_abort ();
  return 0;
}
