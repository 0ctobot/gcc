/* { dg-do run } */

/* The address of v or w goes to a const function as a member of a structure
   that's passed in memory.  FRE can use the result of the first iteration's
   call in the second iteration, which doesn't mention v or w then.  Both have to
   keep their stack slots until the second iteration is done with them.  */

struct S { long pad; int f; int g; };
struct box { struct S *p; long off; };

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

__attribute__((const, noipa)) int *
field (struct box b)
{
  return &b.p->f;
}

__attribute__((const, noipa)) __UINTPTR_TYPE__
field_int (struct box b)
{
  return (__UINTPTR_TYPE__) &b.p->f;
}

__attribute__((noipa)) int
pointer (int sel)
{
  struct S y;
  struct box b;

  b.off = sel;
  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	b.p = sel ? &v : &w;
	set (field (b), i + 100);
      }
      if (i == 0)
	set (&y.f, 42);
    }
  return y.f;
}

__attribute__((noipa)) int
integer (int sel)
{
  struct S y;
  struct box b;

  b.off = sel;
  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	b.p = sel ? &v : &w;
	set_int (field_int (b), i + 100);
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
