/* { dg-do run } */

/* Like stack-var-stored-addr-5.c, but the addresses are loaded from local arrays
   at an index that's only known once the loop is unrolled.  At the point where
   the stores to the caller's memory turn out to be redundant, the definitions
   of the stored values are still loads.  */

struct S { long pad; int f; int g; };

__attribute__((noipa)) int
get (int *p)
{
  return *p;
}

__attribute__((noipa)) int
pointer (struct S **tab, int sel)
{
  struct S y;
  struct S *tmp0[2], *tmp1[2];

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tmp0[i] = &v;
	tmp1[i] = &w;
	tab[0] = tmp0[i * i];
	tab[1] = tmp1[i * i];
	if (i)
	  tab[sel]->f = 100;
      }
      if (i == 0)
	y.f = 42;
    }
  return get (&y.f);
}

/* The same for an integer with a flag in its lowest bit.  */

__attribute__((noipa)) int
integer (__UINTPTR_TYPE__ *tab, int sel)
{
  struct S y;
  struct S *tmp0[2], *tmp1[2];

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tmp0[i] = &v;
	tmp1[i] = &w;
	tab[0] = (__UINTPTR_TYPE__) tmp0[i * i] | 1;
	tab[1] = (__UINTPTR_TYPE__) tmp1[i * i] | 1;
	if (i)
	  ((struct S *) (tab[sel] & ~(__UINTPTR_TYPE__) 1))->f = 100;
      }
      if (i == 0)
	y.f = 42;
    }
  return get (&y.f);
}

/* The same for the address of a member with an unknown offset.  */

__attribute__((noipa)) int
member (int **tab, long k, int sel)
{
  struct S y;
  struct S *tmp0[2], *tmp1[2];

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tmp0[i] = &v;
	tmp1[i] = &w;
	tab[0] = &tmp0[i * i]->f + k;
	tab[1] = &tmp1[i * i]->f + k;
	if (i)
	  *(tab[sel] - 1) = 100;
      }
      if (i == 0)
	y.f = 42;
    }
  return get (&y.f);
}

/* The same for an address that goes through a const function.  */

__attribute__((noinline, noclone, const)) static struct S *
pick (struct S *a, struct S *b, int k)
{
  return k ? a : b;
}

__attribute__((noipa)) int
const_function (struct S **tab, int k, int sel)
{
  struct S y;
  struct S *tmp0[2], *tmp1[2];

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tmp0[i] = &v;
	tmp1[i] = &w;
	tab[0] = pick (tmp0[i * i], tmp1[i * i], k);
	tab[1] = pick (tmp1[i * i], tmp0[i * i], k);
	if (i)
	  tab[sel]->f = 100;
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
  __UINTPTR_TYPE__ itab[2];
  int *mtab[2];

  for (int sel = 0; sel < 2; sel++)
    {
      if (pointer (tab, sel) != 42
	  || integer (itab, sel) != 42
	  || member (mtab, 1, sel) != 42)
	__builtin_abort ();
      for (int k = 0; k < 2; k++)
	if (const_function (tab, k, sel) != 42)
	  __builtin_abort ();
    }
  return 0;
}
