/* { dg-do run } */

/* &s.a[n] with a run-time N can point one past the end of the member array.
   Points-to analysis must know that moving this pointer back by a constant
   gives a pointer into the array.  Otherwise the loads through it are assumed
   to read the members before the array, and the stores through the loaded
   pointers are missed.  */

struct frames { int *base, *limit; int *a[2]; int *last; };

__attribute__((noipa)) long
two (void)
{
  return 2;
}

__attribute__((noinline)) int
index_constant (int *g)
{
  int v = 1, w = 2;
  struct frames s = { g, g, { &v, &w }, g };
  int **p = &s.a[two ()];
  *p[-2] = 7;
  return v;
}

__attribute__((noinline)) int
pointer_plus (int *g)
{
  int v = 1, w = 2;
  struct frames s = { g, g, { &v, &w }, g };
  int **p = s.a + two ();
  p -= 2;
  *p[0] = 7;
  return v;
}

__attribute__((noinline)) int
loop (int *g)
{
  int v = 1, w = 2;
  struct frames s = { g, g, { &v, &w }, g };
  int **p = &s.a[two ()];
  while (p != s.a)
    *(*--p) = 7;
  return v;
}

__attribute__((noinline)) int
two_objects (int *g, int c)
{
  int v = 1, w = 2;
  struct frames s = { g, g, { &v, &w }, g };
  struct frames t = { g, g, { &v, &w }, g };
  long n = two ();
  int **p = c ? &s.a[n] : &t.a[n];
  *p[-2] = 7;
  return v;
}

/* Evaluate the top two entries of a small operand stack.  */

__attribute__((noinline)) int
operand_stack (int *g)
{
  int v = 1, w = 2;
  struct frames s = { g, g, { &v, &w }, g };
  int **top = &s.a[two ()];
  int *r = *--top;
  int *l = *--top;
  *l += *r;
  return v;
}

int
main (void)
{
  int g = 0;

  if (index_constant (&g) != 7)
    __builtin_abort ();
  if (pointer_plus (&g) != 7)
    __builtin_abort ();
  if (loop (&g) != 7)
    __builtin_abort ();
  if (two_objects (&g, 1) != 7 || two_objects (&g, 0) != 7)
    __builtin_abort ();
  if (operand_stack (&g) != 3)
    __builtin_abort ();
  return 0;
}
