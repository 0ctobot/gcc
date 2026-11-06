/* PR c/100529 */
/* { dg-do run } */
/* { dg-additional-options "-std=gnu11 -fopenmp-simd -w" } */

/* The stack space of the variable-sized temporaries in an OpenMP loop is
   reclaimed on every iteration, as in any other loop.  */

extern void abort (void);
extern void *memset (void *, int, __SIZE_TYPE__);

static void *first;

/* Abort if the stack pointer moved since the last reset.  Return the last of
   the N bytes at P.  */

__attribute__ ((noipa)) int
check_frame (int reset, const char *p, int n, ...)
{
  void *f = __builtin_frame_address (0);

  if (reset)
    first = f;
  else if (first != f)
    abort ();
  return p[n - 1];
}

__attribute__ ((noipa)) int
t_statement (int n)
{
  struct S { char a[n]; } x;
  int s = 0;

  memset (&x, 1, n);
#pragma omp simd reduction (+:s)
  for (int i = 0; i < 4; i++)
    s += check_frame (i == 0, ({ struct S t; t = x; t; }).a, n);
  return s;
}

__attribute__ ((noipa)) int
t_block (int n)
{
  struct S { char a[n]; } x, y;
  int s = 0;

  memset (&x, 1, n);
  memset (&y, 2, n);
#pragma omp simd reduction (+:s)
  for (int i = 0; i < 4; i++)
    {
      s += check_frame (i == 0, (i & 1 ? x : y).a, n);
      s++;
    }
  return s;
}

/* A loop in a construct that isn't a loop itself.  */

__attribute__ ((noipa)) int
t_nested (int n)
{
  struct S { char a[n]; } x, y;
  int s = 0, j;

  memset (&x, 1, n);
  memset (&y, 2, n);
#pragma omp simd reduction (+:s)
  for (int i = 0; i < 2; i++)
#pragma omp ordered simd
    for (j = 0; j < 4; j++)
      s += check_frame (j == 0, (j & 1 ? x : y).a, n);
  return s;
}

int
main (void)
{
  if (t_statement (3000) != 4)
    abort ();
  if (t_block (3000) != 10)
    abort ();
  if (t_nested (3000) != 12)
    abort ();
  return 0;
}
