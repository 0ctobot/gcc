/* { dg-do run } */

/* Like stack-var-field-addr-8.c, but the pure accessor is one half of the
   function that uses it.  IPA finds out that rec doesn't read *P, so FRE uses
   the result of the first iteration's call in the second iteration.  Later,
   ivopts turns the sum over L->off into a loop over a pointer, and GCC no
   longer knows this about rec by the time rec is expanded.  Its calls to itself
   still have to count as mentions of their arguments.  */

struct S { long pad; int f; int g; };
struct layout { long pad, off[8]; };

__attribute__ ((noinline, pure)) int *
rec (struct S *p, struct layout *l, int n, int sel, int cnt)
{
  if (n == 0)
    {
      long o = 0;
      for (int i = 0; i < cnt; i++)
	o += l->off[i];
      return (int *) ((char *) p + o);
    }

  struct S y;
  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	*rec (sel ? &v : &w, l, 0, 0, cnt) = i + 100;
      }
      if (i == 0)
	*rec (&y, l, 0, 0, cnt) = 42;
    }
  return (int *) (__INTPTR_TYPE__) y.f;
}

int
main (void)
{
  struct layout l = { 0, { __builtin_offsetof (struct S, f) } };
  volatile int zero = 0, one = 1, eight = 8;

  asm ("" : : "r" (&l) : "memory");
  if ((__INTPTR_TYPE__) rec (0, &l, one, zero, eight) != 42)
    __builtin_abort ();
  if ((__INTPTR_TYPE__) rec (0, &l, one, one, eight) != 42)
    __builtin_abort ();
  return 0;
}
