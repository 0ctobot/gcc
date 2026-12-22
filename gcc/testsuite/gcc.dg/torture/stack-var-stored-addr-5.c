/* { dg-do run } */

/* Like stack-var-stored-addr-1.c, but the addresses are stored in memory that
   belongs to the caller or in static memory.  */

struct S { long pad; int f; int g; };
struct ctx { struct S *slot[2]; int cur; };
static struct S *slot[2];

__attribute__((noipa)) int
get (int *p)
{
  return *p;
}

__attribute__((noipa)) int
caller (struct ctx *c)
{
  struct S y;

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	c->slot[0] = &v;
	c->slot[1] = &w;
	if (i)
	  c->slot[c->cur]->f = i + 100;
      }
      if (i == 0)
	y.f = 42;
    }
  return get (&y.f);
}

__attribute__((noipa)) int
global (int sel)
{
  struct S y;

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	slot[0] = &v;
	slot[1] = &w;
	if (i)
	  slot[sel]->f = i + 100;
      }
      if (i == 0)
	y.f = 42;
    }
  return get (&y.f);
}

int
main (void)
{
  struct ctx c;

  for (c.cur = 0; c.cur < 2; c.cur++)
    if (caller (&c) != 42 || global (c.cur) != 42)
      __builtin_abort ();
  return 0;
}
