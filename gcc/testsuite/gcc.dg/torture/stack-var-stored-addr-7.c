/* { dg-do run } */

/* Like stack-var-stored-addr-5.c, but the addresses go through a local array
   before they end up in the caller's memory.  An unknown index or a pure
   function hides which one is loaded from the array.  The stores to the array
   are redundant in the second iteration of the unrolled loop, and without them
   the loads give the same values as in the first iteration.  */

struct S { long pad; int f; int g; };

__attribute__((noipa)) int
get (int *p)
{
  return *p;
}

__attribute__((noipa)) int
unknown_index (struct S **tab, int k, int sel)
{
  struct S y;
  struct S *tmp[2];

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tmp[0] = &v;
	tmp[1] = &w;
	tab[0] = tmp[k];
	tab[1] = tmp[!k];
	if (i)
	  tab[sel]->f = 100;
      }
      if (i == 0)
	y.f = 42;
    }
  return get (&y.f);
}

__attribute__((noinline, noclone, pure)) static struct S *
pick (struct S **p, int k)
{
  return p[k];
}

__attribute__((noipa)) int
pure_function (struct S **tab, int k, int sel)
{
  struct S y;
  struct S *tmp[2];

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tmp[0] = &v;
	tmp[1] = &w;
	tab[0] = pick (tmp, k);
	tab[1] = pick (tmp, !k);
	if (i)
	  tab[sel]->f = 100;
      }
      if (i == 0)
	y.f = 42;
    }
  return get (&y.f);
}

/* The same for an address that's stored in two halves.  */

__attribute__((noipa)) int
halves (unsigned long long *tab, int k, int sel)
{
  struct S y;
  unsigned int tmp[2][2];

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tmp[0][0] = (__UINTPTR_TYPE__) &v;
	tmp[0][1] = (unsigned long long) (__UINTPTR_TYPE__) &v >> 32;
	tmp[1][0] = (__UINTPTR_TYPE__) &w;
	tmp[1][1] = (unsigned long long) (__UINTPTR_TYPE__) &w >> 32;
	tab[0] = tmp[k][0] | (unsigned long long) tmp[k][1] << 32;
	tab[1] = tmp[!k][0] | (unsigned long long) tmp[!k][1] << 32;
	if (i)
	  ((struct S *) (__UINTPTR_TYPE__) tab[sel])->f = 100;
      }
      if (i == 0)
	y.f = 42;
    }
  return get (&y.f);
}

int
main (void)
{
  struct S *tab[2];
  unsigned long long itab[2];

  for (int sel = 0; sel < 2; sel++)
    for (int k = 0; k < 2; k++)
      if (unknown_index (tab, k, sel) != 42
	  || pure_function (tab, k, sel) != 42
	  || halves (itab, k, sel) != 42)
	__builtin_abort ();
  return 0;
}
