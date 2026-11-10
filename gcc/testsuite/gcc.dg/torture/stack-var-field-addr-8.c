/* { dg-do run } */

/* Like stack-var-field-addr-6.c, but the pure accessor only reads the offset
   of the field from *L, which nothing in the loop changes.  IPA finds that
   out, so FRE uses the result of the first iteration's call in the second
   iteration, after the scope of v and w has ended in between.  The result is
   the only mention of v and w there and has to count as one.  Otherwise they
   can share the stack slot of y.  */

struct S { long pad; int f; int g; };
struct layout { long pad, off; };

__attribute__((noipa)) void
set (int *p, int val)
{
  *p = val;
}

__attribute__((noinline)) int *
field (struct S *p, struct layout *l)
{
  return (int *) ((char *) p + l->off);
}

__attribute__((noipa)) int
foo (int sel, long off)
{
  struct S y;
  struct layout l = { 0, off };

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	set (field (sel ? &v : &w, &l), i + 100);
      }
      if (i == 0)
	set (&y.f, 42);
    }
  return y.f;
}

int
main (void)
{
  if (foo (0, __builtin_offsetof (struct S, f)) != 42)
    __builtin_abort ();
  if (foo (1, __builtin_offsetof (struct S, f)) != 42)
    __builtin_abort ();
  return 0;
}
