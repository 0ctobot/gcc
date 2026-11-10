/* { dg-do run } */

/* Same as stack-var-field-addr-2.c, except that the accessors are pure rather
   than const.  A pure call may read memory reachable from its argument, so LIM
   can't hoist it above the store into v or w that the loop makes, and the call
   stays next to the mentions of v and w.  Even if its result didn't count as a
   mention of them, v, w and y would get separate slots here, unlike in
   stack-var-field-addr-8.c.  */

struct S { long pad; int f; int g; };

volatile int sink;
int gflag;

__attribute__((noipa)) void
use (int *p)
{
  sink += *p;
}

__attribute__((noipa)) void
set (int *p, int val)
{
  *p = val;
}

__attribute__((pure, noipa)) int *
fld (struct S *p)
{
  return &p->f;
}

/* Only discovered to be pure by IPA, since it reads gflag.  */
__attribute__((noinline)) int *
gfld (struct S *p)
{
  return gflag ? &p->f : &p->g;
}

__attribute__((noipa)) int
foo (int sel, int n)
{
  struct S y;
  int first = 1;

  for (int i = 0; __builtin_expect_with_probability (i < n, 1, 0.5); i++)
    {
      {
	struct S v, w;
	struct S *p = sel ? &v : &w;
	int *q = fld (p);
	set (q, i + 100);
      }
      if (first)
	{
	  y.f = 42;
	  first = 0;
	}
      use (&y.f);
    }
  return first ? -1 : y.f;
}

__attribute__((noipa)) int
bar (int sel, int n)
{
  struct S y;
  int first = 1;

  for (int i = 0; __builtin_expect_with_probability (i < n, 1, 0.5); i++)
    {
      {
	struct S v, w;
	struct S *p = sel ? &v : &w;
	int *q = fld (p);
	*q = i + 100;
      }
      if (first)
	{
	  y.f = 42;
	  first = 0;
	}
      use (&y.f);
    }
  return first ? -1 : y.f;
}

__attribute__((noipa)) int
baz (int sel, int n)
{
  struct S y;
  int first = 1;

  for (int i = 0; __builtin_expect_with_probability (i < n, 1, 0.5); i++)
    {
      {
	struct S v, w;
	struct S *p = sel ? &v : &w;
	int *q = gfld (p);
	set (q, i + 100);
      }
      if (first)
	{
	  y.f = 42;
	  first = 0;
	}
      use (&y.f);
    }
  return first ? -1 : y.f;
}

int
main (void)
{
  gflag = 1;
  for (int sel = 0; sel < 2; sel++)
    {
      if (foo (sel, 3) != 42)
	__builtin_abort ();
      if (bar (sel, 3) != 42)
	__builtin_abort ();
      if (baz (sel, 3) != 42)
	__builtin_abort ();
    }
  return 0;
}
