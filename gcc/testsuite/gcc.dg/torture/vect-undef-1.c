/* { dg-do run } */

/* V has no value, and nothing reads it since all of the flags are zero.  A
   vectorized loop still computes what it needs from V in front of the loop, and
   the front end can evaluate V early.  This must not hide from other passes
   that V is undefined.  Otherwise, a select between 1 and V can turn into an
   OR, which uses all bits of V.  */

#define N 39

int in[N + 1], flags[N + 1], out[4 * N];
unsigned char bytes[N];

/* The last iterations don't fill a vector.  They run in a copy of the loop that
   still has a branch, and this copy is unrolled.  */

__attribute__((noipa)) void
convert (int *restrict q, int *restrict c, int a, int b, int d)
{
  int v;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < N; i++)
    bytes[i] = c[i] ? v : N - 1 - i;
}

__attribute__((noipa)) void
invert (int *restrict q, int *restrict c, int a, int b, int d)
{
  int v;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < N; i++)
    out[i] = c[i] ? !v : i == N - 2;
}

/* What the last iterations select doesn't depend on the outer loop.  */

__attribute__((noipa)) void
nest (int *restrict q, int *restrict c, int a, int b, int d)
{
  int v;
  if (a)
    v = q[a] & 1;
  for (int j = 0; j < 4; j++)
    for (int i = 0; i < N; i++)
      out[j * N + i] = c[i] ? !v : i == N - 2;
}

/* Without a loop, both of the conditional blocks store the same vector.  */

__attribute__((noipa)) void
straight (int *restrict q, int *restrict c, int a, int b, int d)
{
  int v;
  if (a)
    v = q[a] & 1;
  if (c[0])
    {
      out[0] = v;
      out[1] = v;
      out[2] = v;
      out[3] = v;
      out[4] = v;
      out[5] = v;
      out[6] = v;
      out[7] = v;
    }
  if (c[1])
    {
      out[8] = v;
      out[9] = v;
      out[10] = v;
      out[11] = v;
      out[12] = v;
      out[13] = v;
      out[14] = v;
      out[15] = v;
    }
  if (b)
    v = 0;
  out[N] = d ? v : 1;
}

/* V is only selected after the loop.  */

__attribute__((noipa)) void
after (int *restrict q, int *restrict c, int a, int b, int d)
{
  int v;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < N; i++)
    out[i] = c[i] ? v : 5;
  if (b)
    v = 0;
  out[N] = d ? v : 1;
}

/* The front end evaluates V in front of the first select.  */

__attribute__((noipa)) void
early (int *restrict q, int *restrict c, int a, int b, int d)
{
  int v;
  if (a)
    v = q[a] & 1;
  out[0] = d && v ? 7 : 9;
  if (b)
    v = 0;
  out[N] = c[0] ? v : 1;
}

/* V only matters for the second loop if a flag is set.  The address that the
   loop loads the flags from must not depend on V.  */

__attribute__((noipa)) void
lookup (int *restrict q, int *restrict c, int a, int b, int d)
{
  unsigned long v;
  if (a)
    v = q[a] & 1;
  for (int i = 0; i < N + 1; i++)
    out[i] = c[i] ? v : 5;
  for (int i = 0; i < N; i++)
    if (c[i])
      out[N + 1 + i] = in[(i + v) % 32];
}

/* Call F with X in many of the registers that it can use.  */

__attribute__((noipa)) void
call (void (*f) (int *, int *, int, int, int), long x)
{
  long b = x, c = x, d = x, e = x, g = x, h = x, i = x, j = x;
  asm volatile ("" : "+g" (b), "+g" (c), "+g" (d), "+g" (e));
  asm volatile ("" : "+g" (g), "+g" (h), "+g" (i), "+g" (j));
  f (in, flags, 0, 0, 0);
  asm volatile ("" : : "g" (b), "g" (c), "g" (d), "g" (e));
  asm volatile ("" : : "g" (g), "g" (h), "g" (i), "g" (j));
}

int
main (void)
{
  call (convert, 0x5a5a5a);
  if (bytes[N - 2] != 1)
    __builtin_abort ();
  call (invert, 0x5a5a5a);
  if (out[N - 2] != 1)
    __builtin_abort ();
  call (nest, 0x5a5a5a);
  if (out[N - 2] != 1)
    __builtin_abort ();
  call (straight, 0x5a5a5a);
  if (out[N] != 1)
    __builtin_abort ();
  call (after, 0x5a5a5a);
  if (out[N] != 1)
    __builtin_abort ();
  call (early, 0x5a5a5a);
  if (out[0] != 9 || out[N] != 1)
    __builtin_abort ();
  out[N + 1] = 1;
  call (lookup, 0x5a5a5a);
  if (out[N + 1] != 1)
    __builtin_abort ();
  return 0;
}
