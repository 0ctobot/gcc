/* { dg-do run } */

/* Another function reads the address of v or w from tab.  IPA finds out that it
   doesn't change tab, so FRE can remove the stores in the second iteration of
   the unrolled loop.  The call in that iteration still uses v or w, but doesn't
   mention them.  */

struct S { long pad; int f; int g; };
struct ref { struct S *p; long off; };

__attribute__((noipa)) void
set (int *p, int val)
{
  *p = val;
}

__attribute__((noinline, noclone)) static void
set_ref (const struct ref *r, int val)
{
  r->p->f = val;
}

__attribute__((noipa)) int
argument (int sel)
{
  struct S y;
  struct ref tab[2] = { };

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tab[0].p = &v;
	tab[1].p = &w;
	set_ref (&tab[sel], i + 100);
      }
      if (i == 0)
	set (&y.f, 42);
    }
  return y.f;
}

struct ref *ref;

__attribute__((noinline, noclone)) static void
set_global_ref (int val)
{
  ref->p->f = val;
}

__attribute__((noipa)) int
global (int sel)
{
  struct S y;
  struct ref tab[2] = { };

  ref = &tab[sel];
  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tab[0].p = &v;
	tab[1].p = &w;
	set_global_ref (i + 100);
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
    if (argument (sel) != 42 || global (sel) != 42)
      __builtin_abort ();
  return 0;
}
