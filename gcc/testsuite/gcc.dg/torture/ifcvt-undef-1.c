/* { dg-do run } */

/* V is only read if one of the flags is set, but it has no value then.  Each
   function has to store 1 for the flags that aren't set, whatever the register
   of V contains.  */

#define N 64

int in[N], out[N], out2[N], flags[N];
unsigned char cin[N], cout[N], cflags[N];

/* V is set in front of the loop if A isn't zero.  */

__attribute__((noipa)) void
f1 (int *restrict p, int *restrict q, int *restrict c, int n, int a)
{
  int v;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < n; i++)
    p[i] = c[i] ? v : 1;
}

__attribute__((noipa)) void
f2 (int *restrict p, int *restrict q, int *restrict c, int n, int a)
{
  _Bool v;
  if (a)
    v = q[a] > 5;
  for (int i = 0; i < n; i++)
    p[i] = c[i] ? 1 : v;
}

/* V is set in every iteration for the next one.  */

__attribute__((noipa)) void
f3 (int *restrict p, int *restrict q, int *restrict c, int n, int a)
{
  int v;
  for (int i = 0; i < n; i++)
    {
      p[i] = c[i] ? v : 1;
      v = q[i] & a;
    }
}

/* The conditional store replaces a one that the loop has stored before.  */

__attribute__((noipa)) void
f4 (int *restrict p, int *restrict q, int *restrict c, int n, int a)
{
  int v;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < n; i++)
    {
      p[i] = 1;
      out2[i] = q[i] * 3;
      if (c[i])
	p[i] = v;
    }
}

/* V is converted to int and back before it's selected.  The last iterations
   don't fill a vector.  */

__attribute__((noipa)) void
f5 (unsigned char *restrict p, unsigned char *restrict q,
    unsigned char *restrict c, int n, int a)
{
  unsigned char v;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < n; i++)
    p[i] = c[i] ? !v : 1;
}

/* Call F with X in many of the registers that it can use.  */

#define CALL(NAME, TYPE, OUT, IN, FLAGS)				\
__attribute__((noipa)) void						\
NAME (void (*f) (TYPE *, TYPE *, TYPE *, int, int), int a, long x)	\
{									\
  long b = x, c = x, d = x, e = x, g = x, h = x, i = x, j = x;		\
  asm volatile ("" : "+g" (b), "+g" (c), "+g" (d), "+g" (e));		\
  asm volatile ("" : "+g" (g), "+g" (h), "+g" (i), "+g" (j));		\
  f (OUT, IN, FLAGS, N - 1, a);						\
  asm volatile ("" : : "g" (b), "g" (c), "g" (d), "g" (e));		\
  asm volatile ("" : : "g" (g), "g" (h), "g" (i), "g" (j));		\
}

CALL (call, int, out, in, flags)
CALL (call_char, unsigned char, cout, cin, cflags)

__attribute__((noipa)) void
check (void)
{
  for (int i = 0; i < N - 1; i++)
    if (out[i] != 1)
      __builtin_abort ();
}

int
main (void)
{
  call (f1, 0, 0x5a5a5a);
  check ();
  call (f4, 0, 0x5a5a5a);
  check ();
  call_char (f5, 0, 0x5a5a5a);
  for (int i = 0; i < N - 1; i++)
    if (cout[i] != 1)
      __builtin_abort ();
  for (int i = 0; i < N; i++)
    in[i] = 1;
  for (int i = 1; i < N; i++)
    flags[i] = i & 2;
  call (f3, 1, 0x5a5a5a);
  check ();
  for (int i = 0; i < N; i++)
    flags[i] = 1;
  call (f2, 0, 0x5a5a5a);
  check ();
  return 0;
}
