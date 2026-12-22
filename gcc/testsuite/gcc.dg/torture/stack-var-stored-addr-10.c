/* { dg-do run } */

/* Like stack-var-stored-addr-1.c, but the loop isn't unrolled.  The part of its
   body up to the exit in the middle of the scope is copied in front of the loop
   instead, and the loop then starts with the end of the scope.  The next
   iteration stores the addresses that tab already holds.  Without these stores,
   nothing in the loop mentions v or w except for the end of their scope, but y
   must not get the stack slot of one of them.  */

struct S { long pad; int f; int g; };

__attribute__((noipa)) void
set (int *p, int val)
{
  *p = val;
}

__attribute__((noipa, noreturn)) void
die (void)
{
  __builtin_abort ();
}

__attribute__((noipa)) int
no_return (int n, int sel, int first)
{
  struct S y;
  struct S *tab[2];

  for (int i = 0; ; i++)
    {
      {
	struct S v, w;
	tab[0] = &v;
	tab[1] = &w;
	tab[sel]->f = i + 100;
	if (i > 100)
	  die ();
      }
      if (i == first)
	set (&y.f, 42);
      if (i == n)
	break;
    }
  return y.f;
}

__attribute__((noipa)) int
leave (int n, int sel, int first)
{
  struct S y;
  struct S *tab[2];

  for (int i = 0; ; i++)
    {
      {
	struct S v, w;
	tab[0] = &v;
	tab[1] = &w;
	tab[sel]->f = i + 100;
	if (i == n)
	  break;
      }
      if (i == first)
	set (&y.f, 42);
    }
  return y.f;
}

int
main (void)
{
  for (int sel = 0; sel < 2; sel++)
    if (no_return (3, sel, 0) != 42 || leave (3, sel, 0) != 42)
      __builtin_abort ();
  return 0;
}
