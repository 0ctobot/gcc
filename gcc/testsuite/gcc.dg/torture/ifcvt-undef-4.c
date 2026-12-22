/* { dg-do run } */

/* V is only read if one of the flags is set, but it has no value then.  The
   source doesn't choose between V and one directly here, only the converted
   loop does.  */

#define N 32

int in[N], flags[N], out[N];
_Bool decided = 1;
unsigned out3[N];

/* A calculation that keeps the condition in front of it apart from the one
   behind it.  */

#define CALCULATE(X)							\
  X = X * 3 + 1; X ^= X >> 3; X = X * 5 + 7; X ^= X >> 5;		\
  X = X * 9 + 3; X ^= X >> 7; X = X * 11 + 5; X ^= X >> 9;		\
  X = X * 13 + 9; X ^= X >> 11; X = X * 17 + 1; X ^= X >> 2

/* Both arms do the same operation with another operand.  */

__attribute__((noipa)) int
f1 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  int v, r = 0;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < N; i++)
    if (c[i])
      r += v;
    else
      r += 1;
  return r;
}

__attribute__((noipa)) int
f2 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  int v;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < N; i++)
    p[i] = c[i] ? q[i] ^ v : q[i] ^ 1;
  return N;
}

/* A product stays the same when it's multiplied by one.  */

__attribute__((noipa)) int
f3 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  unsigned v, r = 5, s = 7;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < N; i++)
    if (c[i] > 3)
      r *= v;
    else if (c[i] > 2)
      s *= v;
  return r * 4 + s + 5;
}

/* V is copied to another variable first.  */

__attribute__((noipa)) int
f4 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  int v;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < N; i++)
    {
      int t, y = q[i];
      if (c[i])
	y = v;
      unsigned x = q[i];
      CALCULATE (x);
      out3[i] = x;
      if (c[i])
	t = y;
      else
	t = 1;
      p[i] = t;
    }
  return N;
}

__attribute__((noipa)) int
f5 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  unsigned v, r = N;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < N; i++)
    {
      unsigned y = q[i];
      if (c[i])
	y = v;
      unsigned x = q[i];
      CALCULATE (x);
      out3[i] = x;
      if (c[i])
	r *= y;
    }
  return r;
}

/* V is stored where the loop stores one later.  */

__attribute__((noipa)) int
f6 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  int v, r = N;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < N; i++)
    {
      p[i] = q[i];
      if (c[i])
	p[i] = v;
      unsigned x = q[i];
      CALCULATE (x);
      out3[i] = x;
      if (c[i])
	r += 3;
      else
	p[i] = 1;
    }
  return r;
}

/* The nested loop is copied for outer loop vectorization.  V is set for the
   next iteration of the outer loop.  */

__attribute__((noipa)) int
f7 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  int v, r = 0;
  for (int j = 0; j <= a; j++)
    {
      for (int i = 0; i < N; i++)
	if (c[i])
	  r += v;
	else
	  r += 1;
      v = q[j] & 1;
    }
  return r;
}

/* The condition that reads V is combined with the one in front of it.  */

__attribute__((noipa)) int
f8 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  _Bool v;
  int r = 0;
  if (a)
    v = q[a] > 5;
  for (int i = 0; i < N; i++)
    {
      if (c[i])
	if (!v)
	  continue;
      r++;
    }
  return r;
}

/* The same with conditions that don't change in the loop.  */

__attribute__((noipa)) int
f9 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  _Bool v, d = !c[a];
  int r = 0;
  if (a)
    v = q[a] > 5;
  for (int i = 0; i < N; i++)
    {
      if (!d)
	if (!v)
	  continue;
      r++;
    }
  return r;
}

__attribute__((noipa)) int
f10 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  _Bool v, w, d = decided;
  int r = 0, s = 0;
  if (a)
    v = q[a] > 5;
  if (a)
    w = q[a + 1] > 7;
  for (int i = 0; i < N; i++)
    {
      if (d)
	goto one;
      if (v)
	goto one;
      if (!w)
	goto one;
      s += q[i] + 1;
      continue;
    one:
      r += q[i] + 1;
    }
  return r + s * 2;
}

/* Y has no value in the first iteration, and it isn't known to be zero or one
   in the next ones.  */

__attribute__((noipa)) int
f11 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  int y;
  if (a)
    y = q[a] & 1;
  for (int i = 0; i < 8; i++)
    {
      p[i] = c[i] ? y : 1;
      y = q[i];
    }
  return N;
}

__attribute__((noipa)) void
nothing (void)
{
}

/* Both conditions are negated.  GCC combines the two negations to the negation
   of a bitwise OR if it calculates them in front of the loop.  The call makes
   sure that V is in one of the registers that have a value from the caller.  */

__attribute__((noipa)) int
f12 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  _Bool v, d = decided;
  int r = 0, s = 0;
  if (a)
    v = q[a] > 5;
  nothing ();
  for (int i = 0; i < N; i++)
    {
      if (!d)
	if (!v)
	  if (q[i] == 0)
	    s += 3;
      r += q[i] + 1;
    }
  return r + s;
}

/* The front end already merges the two conditions to `(d | v) == 0'.  */

__attribute__((noipa)) int
f13 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  int v, d = decided, r = 0, s = 0;
  if (a)
    v = q[a] & 1;
  nothing ();
  for (int i = 0; i < N; i++)
    {
      if (!(d || v))
	s += q[i] + 3;
      r += q[i] + 1;
    }
  return r + s;
}

/* The same with three conditions that have the type _Bool.  */

__attribute__((noipa)) int
f14 (int *restrict q, int *restrict c, int *restrict p, int a)
{
  _Bool v, w, d = decided;
  int r = 0, s = 0;
  if (a)
    {
      v = q[a] > 5;
      w = q[a] > 7;
    }
  nothing ();
  for (int i = 0; i < N; i++)
    {
      if (!(d || v || w))
	s += q[i] + 3;
      r += q[i] + 1;
    }
  return r + s;
}

/* Call F with X in many of the registers that it can use.  */

__attribute__((noipa)) int
call (int (*f) (int *, int *, int *, int), long x)
{
  long b = x, c = x, d = x, e = x, g = x, h = x, i = x, j = x;
  asm volatile ("" : "+g" (b), "+g" (c), "+g" (d), "+g" (e));
  asm volatile ("" : "+g" (g), "+g" (h), "+g" (i), "+g" (j));
  int r = f (in, flags, out, 0);
  asm volatile ("" : : "g" (b), "g" (c), "g" (d), "g" (e));
  asm volatile ("" : : "g" (g), "g" (h), "g" (i), "g" (j));
  return r;
}

/* Return the number of ones in OUT and clear it.  */

__attribute__((noipa)) int
count_ones (void)
{
  int n = 0;
  for (int i = 0; i < N; i++)
    {
      n += out[i] == 1;
      out[i] = 0;
    }
  return n;
}

int
main (void)
{
  if (call (f1, 0x5a5a5a) != N)
    __builtin_abort ();
  if (call (f2, 0x5a5a5a) != N || count_ones () != N)
    __builtin_abort ();
  if (call (f3, 0x5a5a5a) != N)
    __builtin_abort ();
  if (call (f4, 0x5a5a5a) != N || count_ones () != N)
    __builtin_abort ();
  if (call (f5, 0x5a5a5a) != N)
    __builtin_abort ();
  if (call (f6, 0x5a5a5a) != N || count_ones () != N)
    __builtin_abort ();
  if (call (f7, 0x5a5a5a) != N)
    __builtin_abort ();
  if (call (f8, 0x5a5a5a) != N)
    __builtin_abort ();
  if (call (f9, 0x5a5a5a) != N)
    __builtin_abort ();
  if (call (f10, 0x5a5a5a) != N)
    __builtin_abort ();
  if (call (f11, 0x5a5a5a) != N || count_ones () != 8)
    __builtin_abort ();
  if (call (f12, 0x5a5a5a) != N)
    __builtin_abort ();
  if (call (f13, 0x5a5a5a) != N)
    __builtin_abort ();
  if (call (f14, 0x5a5a5a) != N)
    __builtin_abort ();
  return 0;
}
