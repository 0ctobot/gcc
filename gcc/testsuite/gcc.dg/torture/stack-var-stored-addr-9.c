/* { dg-do run } */

/* Like stack-var-stored-addr-1.c, but the second iteration of the unrolled loop
   doesn't store the addresses again in the first place.  All that it does with
   them is to compare them with the ones from the first iteration or to subtract
   the ones in tab from them, and both of that folds.  Nothing in the second
   iteration mentions v or w then, except for the end of their scope.  */

typedef __UINTPTR_TYPE__ uintptr_t;
struct S { long pad; int f; int g; };

__attribute__((noipa)) void
set (int *p, int val)
{
  *p = val;
}

__attribute__((noipa)) int
compare (int sel)
{
  struct S y;
  uintptr_t tab[2];
  uintptr_t old_v = 0, old_w = 0;

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	if (i == 0 || old_v != (uintptr_t) &v || old_w != (uintptr_t) &w)
	  {
	    old_v = (uintptr_t) &v;
	    old_w = (uintptr_t) &w;
	    tab[0] = (uintptr_t) &v;
	    tab[1] = (uintptr_t) &w;
	  }
	set (&((struct S *) tab[sel])->f, i + 100);
      }
      if (i == 0)
	set (&y.f, 42);
    }
  return y.f;
}

__attribute__((noipa)) int
subtract (int sel)
{
  struct S y;
  uintptr_t tab[2] = { };

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	if (i == 0)
	  {
	    tab[0] = (uintptr_t) &v;
	    tab[1] = (uintptr_t) &w;
	  }
	uintptr_t off = (sel
			 ? (uintptr_t) &w - tab[1]
			 : (uintptr_t) &v - tab[0]);
	set (&((struct S *) (tab[sel] + off))->f, i + 100);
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
    if (compare (sel) != 42 || subtract (sel) != 42)
      __builtin_abort ();
  return 0;
}
