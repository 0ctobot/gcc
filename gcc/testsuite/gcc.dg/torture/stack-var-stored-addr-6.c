/* { dg-do run } */

/* Like stack-var-stored-addr-1.c, but the stored addresses are SSA names.  Jump
   threading copies the loop body late, which leaves the stores in the second
   copy to the dominator pass rather than FRE.  */

struct S { long pad; int f[4]; };

__attribute__((noipa)) void
set (int *p, int val)
{
  *p = val;
}

__attribute__((noipa)) int
foo (int sel, int k)
{
  struct S y;
  int *tab[2];

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	tab[0] = &v.f[k];
	tab[1] = &w.f[k];
	set (tab[sel], i + 100);
      }
      if (i == 0)
	for (int j = 0; j < 4; j++)
	  set (&y.f[j], 42);
    }
  return y.f[k];
}

int
main (void)
{
  for (int sel = 0; sel < 2; sel++)
    for (int k = 0; k < 4; k++)
      if (foo (sel, k) != 42)
	__builtin_abort ();
  return 0;
}
