/* { dg-do run } */
/* { dg-additional-options "-fno-vect-cost-model" } */

/* V is only read if one of the flags is set, but it has no value then.  The
   other value that the loop stores isn't constant, and it becomes one in one of
   the iterations when the loop is unrolled.  */

#define N 64

int in[N], out[N], flags[N];
int src[N], dst[N], divisor[N];
int last;

/* DST and SRC can be vectorized without the rest of the loop.  */

__attribute__((noipa)) void
f1 (int *restrict p, int *restrict q, int *restrict c, int *restrict d,
    int *restrict s, int *restrict x, int a)
{
  int v;
  if (a)
    v = q[a] & 1;
  int r = 1000000;
  for (int i = 0; i < 9; i++)
    {
      d[4 * i] = s[4 * i] + 1;
      d[4 * i + 1] = s[4 * i + 1] + 2;
      d[4 * i + 2] = s[4 * i + 2] + 3;
      d[4 * i + 3] = s[4 * i + 3] + 4;
      p[i] = c[i] ? v : 9 - i;
      r = r / x[i] + 1;
    }
  last = r;
}

/* The conditional store replaces what the loop has stored before.  */

__attribute__((noipa)) void
f2 (int *restrict p, int *restrict q, int *restrict c, int *restrict d,
    int *restrict s, int *restrict x, int a)
{
  int v;
  if (a)
    v = q[a] & 1;
  int r = 1000000;
  for (int i = 0; i < 9; i++)
    {
      d[4 * i] = s[4 * i] + 1;
      d[4 * i + 1] = s[4 * i + 1] + 2;
      d[4 * i + 2] = s[4 * i + 2] + 3;
      d[4 * i + 3] = s[4 * i + 3] + 4;
      p[i] = 9 - i;
      if (c[i])
	p[i] = v;
      r = r / x[i] + 1;
    }
  last = r;
}

/* The nested loop is copied for outer loop vectorization, too.  V is set for
   the next iteration of the outer loop.  */

__attribute__((noipa)) void
f3 (int *restrict p, int *restrict q, int *restrict c, int *restrict d,
    int *restrict s, int *restrict x, int a)
{
  int v;
  int r = 1000000;
  for (int j = 0; j <= a; j++)
    {
      for (int i = 0; i < 9; i++)
	{
	  d[4 * i] = s[4 * i] + 1;
	  d[4 * i + 1] = s[4 * i + 1] + 2;
	  d[4 * i + 2] = s[4 * i + 2] + 3;
	  d[4 * i + 3] = s[4 * i + 3] + 4;
	  p[i] = c[i] ? v : 9 - i;
	  r = r / x[i] + 1;
	}
      v = q[j] & 1;
    }
  last = r;
}

/* All of the loop can be vectorized.  */

__attribute__((noipa)) void
f4 (int *restrict p, int *restrict q, int *restrict c, int *restrict d,
    int *restrict s, int *restrict x, int a)
{
  int v;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < 9; i++)
    p[i] = c[i] ? v : 9 - i;
}

/* Call F with X in many of the registers that it can use.  */

__attribute__((noipa)) void
call (void (*f) (int *, int *, int *, int *, int *, int *, int), long x)
{
  long b = x, c = x, d = x, e = x, g = x, h = x, i = x, j = x;
  asm volatile ("" : "+g" (b), "+g" (c), "+g" (d), "+g" (e));
  asm volatile ("" : "+g" (g), "+g" (h), "+g" (i), "+g" (j));
  f (out, in, flags, dst, src, divisor, 0);
  asm volatile ("" : : "g" (b), "g" (c), "g" (d), "g" (e));
  asm volatile ("" : : "g" (g), "g" (h), "g" (i), "g" (j));
}

__attribute__((noipa)) void
check (void)
{
  for (int i = 0; i < 9; i++)
    {
      if (out[i] != 9 - i)
	__builtin_abort ();
      out[i] = 0;
    }
}

int
main (void)
{
  for (int i = 0; i < N; i++)
    divisor[i] = 2;
  call (f1, 0x5a5a5a);
  check ();
  call (f2, 0x5a5a5a);
  check ();
  call (f3, 0x5a5a5a);
  check ();
  call (f4, 0x5a5a5a);
  check ();
  return 0;
}
