/* { dg-do run } */

/* A call that only happens in the first iteration stores the addresses of v and
   w in tab.  After the loop is unrolled, the second iteration uses one of them
   through tab without mentioning it, and y must not get its stack slot.  */

struct S { long pad; int f; int g; };

__UINTPTR_TYPE__ tab[2];

__attribute__((noipa)) void
store_addrs (struct S *p, struct S *q)
{
  tab[0] = (__UINTPTR_TYPE__) p;
  tab[1] = (__UINTPTR_TYPE__) q;
}

__attribute__((noipa)) void
use (struct S *p)
{
  __asm__ volatile ("" : : "r" (p) : "memory");
}

__attribute__((noipa)) int
foo (int sel)
{
  struct S y;

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	if (i == 0)
	  store_addrs (&v, &w);
	if (tab[0] == (__UINTPTR_TYPE__) &v && tab[1] == (__UINTPTR_TYPE__) &w)
	  ((struct S *) tab[sel])->f = i;
      }
      if (i == 0)
	y.f = 42;
    }
  use (&y);
  return y.f;
}

int
main (void)
{
  for (int sel = 0; sel < 2; sel++)
    if (foo (sel) != 42)
      __builtin_abort ();
  return 0;
}
