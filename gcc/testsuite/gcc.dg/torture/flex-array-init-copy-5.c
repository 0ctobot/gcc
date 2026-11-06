/* A const object can be copied into a member of another const object.  An
   assignment from the outer object must copy the data of a flexible array
   member that's inside of it from memory, since the member has no size that a
   separate store could use.  */
/* { dg-do run } */
/* { dg-options "-std=gnu11" } */

struct S { int a; char s[]; };
union U { struct S m; char pad[40]; };
struct W { int x; union U u; };
struct CW { int x; const union U u; };
struct B { int a; char b; char s[]; };
struct M { struct B t; int z; };
struct WM { struct M u; int z; };

static const union U c = { .m = { 1, "abc" } };
static const struct W k = { 1, c };
static const struct CW ck = { 1, c };
static const struct M m = { { 1, 2, "a" }, 4 };
static const struct WM wm = { m, 5 };

struct W r;

__attribute__((noipa)) void
copy_local (void *p)
{
  struct CW w = ck;
  __builtin_memcpy (p, &w, sizeof w);
}

__attribute__((noipa)) void
copy_wm (struct WM *p)
{
  *p = wm;
}

int
main (void)
{
  r = k;
  if (r.x != 1 || r.u.m.a != 1
      || __builtin_strcmp (r.u.pad + sizeof (int), "abc") != 0)
    __builtin_abort ();

  struct CW l;
  copy_local (&l);
  if (l.x != 1 || l.u.m.a != 1
      || __builtin_strcmp (l.u.pad + sizeof (int), "abc") != 0)
    __builtin_abort ();

  struct WM w;
  copy_wm (&w);
  if (w.u.t.a != 1 || w.u.t.b != 2 || w.u.z != 4 || w.z != 5)
    __builtin_abort ();
  return 0;
}
