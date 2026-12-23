/* { dg-do run } */
/* { dg-additional-options "-fno-strict-aliasing" } */

/* A loop that stores a _Bool under a condition can find any other value in that
   byte.  The byte has to stay the same if the condition is false, and it has to
   become zero or one if it's true.  */

#define N 64

typedef unsigned char u8;
enum flag : _Bool { OFF, ON };
union both { _Bool b; u8 c; };

u8 cond[N], cond2[N], old[N], out[N], out2[N];
_Bool bcond[N];
int src[N], dst[N], ones[N], last;

__attribute__((noipa)) void
f1 (u8 *restrict p, u8 *restrict q, _Bool *restrict c)
{
  for (int i = 0; i < N; i++)
    {
      p[i] = 7;
      q[i] = 7;
      if (c[i])
	{
	  *(_Bool *) &p[i] = 1;
	  *(_Bool *) &q[i] = 1;
	}
    }
}

__attribute__((noipa)) void
f2 (u8 *restrict p, u8 *restrict q, u8 *restrict c, u8 *restrict r)
{
  for (int i = 0; i < N; i++)
    {
      p[i] = r[i];
      q[i] = 7;
      if (c[i])
	{
	  *(_Bool *) &p[i] = 0;
	  q[i] = 5;
	}
    }
}

/* An enum can have the precision of a _Bool, too.  */

__attribute__((noipa)) void
f3 (u8 *restrict p, u8 *restrict q, u8 *restrict c, u8 *restrict r)
{
  for (int i = 0; i < N; i++)
    {
      p[i] = r[i];
      q[i] = r[i];
      if (c[i])
	{
	  *(enum flag *) &p[i] = ON;
	  *(enum flag *) &q[i] = OFF;
	}
    }
}

/* The byte is a _Bool until the other arm stores something else.  */

__attribute__((noipa)) void
f4 (u8 *restrict p, u8 *restrict q, u8 *restrict c, u8 *restrict d,
    u8 *restrict r)
{
  for (int i = 0; i < N; i++)
    {
      *(_Bool *) &p[i] = r[i] > 3;
      q[i] = 7;
      if (c[i])
	p[i] = r[i];
      else if (d[i])
	{
	  *(_Bool *) &p[i] = 1;
	  q[i] = 5;
	}
    }
}

/* The division keeps this loop from being vectorized, but the statements in
   front of it can be.  */

#define STATEMENTS(D, S)						\
  D[4 * i] = S[4 * i] + 1; D[4 * i + 1] = S[4 * i + 1] + 2;		\
  D[4 * i + 2] = S[4 * i + 2] + 3; D[4 * i + 3] = S[4 * i + 3] + 4

__attribute__((noipa)) int
f5 (u8 *restrict c, u8 *restrict r, int *restrict d, int *restrict s,
    int *restrict x, int k)
{
  union both a[N / 4];
  int res = 1000000;
  for (int i = 0; i < N / 4; i++)
    a[i].c = r[i] + 1;
  for (int i = 0; i < N / 4; i++)
    {
      STATEMENTS (d, s);
      if (c[i])
	a[i].b = 1;
      res = res / x[i] + 1;
    }
  last = res;
  return a[k].c;
}

/* Only some of the elements are ever set.  */

__attribute__((noipa)) int
f6 (u8 *restrict c, int *restrict d, int *restrict s, int *restrict x, int k)
{
  _Bool seen[N / 4];
  int res = 1000000;
  for (int i = 0; i < N / 4; i++)
    {
      STATEMENTS (d, s);
      if (c[i])
	seen[i] = 1;
      res = res / x[i] + 1;
    }
  last = res;
  return seen[k];
}

/* The address of the byte can be a constant, too.  */

struct state { int n; union both u, v; } state;
union both flags[4];

__attribute__((noipa)) void
f7 (u8 *restrict c, u8 *restrict r, int *restrict d, int *restrict s,
    int *restrict x)
{
  int res = 1000000;
  for (int i = 0; i < N / 4; i++)
    {
      STATEMENTS (d, s);
      state.u.c = r[i];
      flags[3].c = 7;
      if (c[i])
	{
	  state.u.b = 1;
	  flags[3].b = 1;
	}
      res = res / x[i] + 1;
    }
  last = res;
}

__attribute__((noipa)) int
get (struct state *p)
{
  return p->u.c + p->v.c;
}

__attribute__((noipa)) int
f8 (u8 *restrict c, u8 *restrict r, int *restrict d, int *restrict s,
    int *restrict x)
{
  struct state st;
  int res = 1000000;
  for (int i = 0; i < N / 4; i++)
    {
      STATEMENTS (d, s);
      st.u.c = r[i];
      st.v.c = 7;
      if (c[i])
	{
	  st.u.b = 1;
	  st.v.b = 0;
	}
      res = res / x[i] + 1;
    }
  last = res;
  return get (&st);
}

/* Leave something else than zero or one on the stack.  */

__attribute__((noipa)) void
fill_stack (void)
{
  volatile u8 a[1024];
  for (int i = 0; i < 1024; i++)
    a[i] = 0x5a;
}

/* Abort if ARRAY doesn't contain NEW where the condition is true, and OLD
   elsewhere.  */

#define CHECK(ARRAY, NEW, OLD)						\
  for (int i = 0; i < N; i++)						\
    if (ARRAY[i] != (cond[i] ? (NEW) : (OLD)))				\
      __builtin_abort ();

int
main (void)
{
  for (int i = 0; i < N; i++)
    {
      cond[i] = bcond[i] = i % 3 == 1;
      cond2[i] = i % 5 == 2;
      old[i] = 0xa5 ^ i;
      ones[i] = 1;
    }

  f1 (out, out2, bcond);
  CHECK (out, 1, 7);
  CHECK (out2, 1, 7);

  f2 (out, out2, cond, old);
  CHECK (out, 0, old[i]);
  CHECK (out2, 5, 7);

  f3 (out, out2, cond, old);
  CHECK (out, 1, old[i]);
  CHECK (out2, 0, old[i]);

  f4 (out, out2, cond, cond2, old);
  CHECK (out, old[i], 1);
  CHECK (out2, 7, cond2[i] ? 5 : 7);

  for (int k = 0; k < N / 4; k++)
    {
      if (f5 (cond, old, dst, src, ones, k) != (cond[k] ? 1 : old[k] + 1))
	__builtin_abort ();
      fill_stack ();
      if (cond[k] && f6 (cond, dst, src, ones, k) != 1)
	__builtin_abort ();
    }

  for (int k = 0; k < 3; k++)
    {
      int i = k + N / 4 - 1;
      f7 (cond + k, old + k, dst, src, ones);
      if (state.u.c != (cond[i] ? 1 : old[i])
	  || flags[3].c != (cond[i] ? 1 : 7))
	__builtin_abort ();
      if (f8 (cond + k, old + k, dst, src, ones) != (cond[i] ? 1 : old[i] + 7))
	__builtin_abort ();
    }

  return 0;
}
