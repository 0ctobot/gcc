/* { dg-do run } */
/* { dg-additional-options "-fsplit-loops" } */

/* V has no value, and nothing reads it since all of the flags are zero.  When
   the loop is split at V, V decides where the first loop ends and where the
   second loop starts.  */

#define N 21

int in[N], flags[N], out[N];
long done[N];

__attribute__((noipa)) void
bound (int *q, int *restrict c, int a, int n)
{
  int v;
  if (a)
    v = q[a] & 3;
  for (int i = 0; i < n; i++)
    {
      if (c[i])
	if (i < v)
	  out[i] = 1;
      done[i] = 32;
    }
}

/* Here, V is the first value of the variable that gets compared.  */

__attribute__((noipa)) void
start (int *q, int *restrict c, int a, int n)
{
  int v;
  if (a)
    v = q[a] & 3;
  for (int i = 0; i < n; i++, v++)
    {
      if (c[i])
	if (v < 10)
	  out[i] = 1;
      done[i] = 32;
    }
}

/* Call F with X in many of the registers that it can use.  */

__attribute__((noipa)) void
call (void (*f) (int *, int *, int, int), long x)
{
  long b = x, c = x, d = x, e = x, g = x, h = x, i = x, j = x;
  asm volatile ("" : "+g" (b), "+g" (c), "+g" (d), "+g" (e));
  asm volatile ("" : "+g" (g), "+g" (h), "+g" (i), "+g" (j));
  f (in, flags, 0, N);
  asm volatile ("" : : "g" (b), "g" (c), "g" (d), "g" (e));
  asm volatile ("" : : "g" (g), "g" (h), "g" (i), "g" (j));
}

__attribute__((noipa)) void
check (void)
{
  for (int i = 0; i < N; i++)
    {
      if (done[i] != 32 || out[i])
	__builtin_abort ();
      done[i] = 0;
    }
}

int
main (void)
{
  call (bound, 0x5a5a5a5a);
  check ();
  call (start, 0x5a5a5a5a);
  check ();
  return 0;
}
