/* { dg-do run } */

/* The loop stores the addresses of v and w in tab and then uses one of them.
   After the loop is unrolled, tab already holds both addresses in the second
   iteration, and the stores there are redundant.  Once they're gone, nothing
   mentions v or w in that iteration, but y must not get the stack slot of one of
   them.  */

struct S { long pad; int f; int g; };

__attribute__((noipa)) void
set (int *p, int val)
{
  *p = val;
}

__attribute__((noipa)) void
set_int (__UINTPTR_TYPE__ addr, int val)
{
  *(int *) addr = val;
}

__attribute__((noipa)) int
pointer (int sel)
{
  struct S y;
  struct S *tab[2];

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tab[0] = &v;
	tab[1] = &w;
	set (&tab[sel]->f, i + 100);
      }
      if (i == 0)
	set (&y.f, 42);
    }
  return y.f;
}

/* The same with addresses that are stored as integers.  */

__attribute__((noipa)) int
integer (int sel)
{
  struct S y;
  __UINTPTR_TYPE__ tab[2];

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tab[0] = (__UINTPTR_TYPE__) &v.f;
	tab[1] = (__UINTPTR_TYPE__) &w.f;
	set_int (tab[sel], i + 100);
      }
      if (i == 0)
	set (&y.f, 42);
    }
  return y.f;
}

int
main (void)
{
  for (int sel = 0; sel < 2; sel++)
    if (pointer (sel) != 42 || integer (sel) != 42)
      __builtin_abort ();
  return 0;
}
