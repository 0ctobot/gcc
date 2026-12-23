/* { dg-do run } */

/* V has no value, and nothing reads it since I is negative.  This must not turn
   into a single unsigned comparison of I and V, which uses V in any case.  */

#define N 40

int in[N], flags[N], out[N];

__attribute__((noipa)) int
simple (int *restrict q, int *restrict c, int a, int b, int i)
{
  int v;
  if (a)
    v = q[a] & 255;
  if (i >= 0 && i < v)
    return 1;
  return 2;
}

/* The conversion is evaluated together with the first comparison.  */

__attribute__((noipa)) int
convert (int *restrict q, int *restrict c, int a, int b, int i)
{
  unsigned int v;
  if (a)
    v = q[a] & 255;
  if (i < 0 || i >= (int) v)
    return 2;
  return 1;
}

/* The front end evaluates the first I < V even if I is negative.  This doesn't
   prove that V has a value.  */

__attribute__((noipa)) int
twice (int *restrict q, int *restrict c, int a, int b, int i)
{
  int v, r = 2;
  if (a)
    v = q[a] & 255;
  if (i >= 0 && i < v)
    r = 3;
  if (b)
    v = q[b] & 1;
  if (i >= 0 && i < v)
    r = 1;
  return r;
}

/* A vectorized loop copies V into a vector even if all of the flags are zero.
   This doesn't prove that V has a value.  */

__attribute__((noipa)) int
after (int *restrict q, int *restrict c, int a, int b, int i)
{
  int v;
  if (a)
    v = q[a] & 255;
  for (int j = 0; j < N; j++)
    out[j] = c[j] ? v : 5;
  if (b)
    v = 0;
  if (i >= 0 && i < v)
    return 1;
  return 2;
}

/* Call F with X in many of the registers that it can use.  */

__attribute__((noipa)) int
call (int (*f) (int *, int *, int, int, int), long x)
{
  long b = x, c = x, d = x, e = x, g = x, h = x, i = x, j = x;
  asm volatile ("" : "+g" (b), "+g" (c), "+g" (d), "+g" (e));
  asm volatile ("" : "+g" (g), "+g" (h), "+g" (i), "+g" (j));
  int r = f (in, flags, 0, 0, -(__INT_MAX__ >> 6) - 1);
  asm volatile ("" : : "g" (b), "g" (c), "g" (d), "g" (e));
  asm volatile ("" : : "g" (g), "g" (h), "g" (i), "g" (j));
  return r;
}

int
main (void)
{
  if (call (simple, -1) != 2)
    __builtin_abort ();
  if (call (convert, -1) != 2)
    __builtin_abort ();
  if (call (twice, -1) != 2)
    __builtin_abort ();
  if (call (after, -1) != 2)
    __builtin_abort ();
  return 0;
}
