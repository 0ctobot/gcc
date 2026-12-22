/* { dg-do run } */

/* Like stack-var-stored-addr-1.c, but the address is stored as a pointer and
   comes back as an integer or in two halves.  */

struct S { long pad; int f; int g; };
union U
{
  struct S *p;
  __UINTPTR_TYPE__ i;
  unsigned int half[2];
};

__attribute__((noipa)) void
set (int *p, int val)
{
  *p = val;
}

__attribute__((noipa)) void
set_int (__UINTPTR_TYPE__ addr, int val)
{
  ((struct S *) addr)->f = val;
}

__attribute__((noipa)) void
set_halves (unsigned int half0, unsigned int half1, int val)
{
  union U u;
  u.p = 0;
  u.half[0] = half0;
  if (sizeof (u.p) > sizeof (half0))
    u.half[1] = half1;
  u.p->f = val;
}

__attribute__((noipa)) int
integer (int sel)
{
  struct S y;
  union U tab[2];

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tab[0].p = &v;
	tab[1].p = &w;
	set_int (tab[sel].i, i + 100);
      }
      if (i == 0)
	set (&y.f, 42);
    }
  return y.f;
}

__attribute__((noipa)) int
halves (int sel)
{
  struct S y;
  union U tab[2] = { };

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tab[0].p = &v;
	tab[1].p = &w;
	set_halves (tab[sel].half[0], tab[sel].half[1], i + 100);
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
    if (integer (sel) != 42 || halves (sel) != 42)
      __builtin_abort ();
  return 0;
}
