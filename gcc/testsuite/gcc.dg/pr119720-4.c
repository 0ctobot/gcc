/* PR tree-optimization/119720 */
/* { dg-do compile { target aarch64*-*-* i?86-*-* x86_64-*-* } } */
/* { dg-options "-O2 -fno-strict-aliasing -fdump-tree-phiopt2-details" } */

/* One of the two fields is read in any case, and the element of a declared
   array exists as a whole then, whatever its index is.  An array that's reached
   through a pointer doesn't tell that much, and neither does a declared array
   of unknown size.  */

struct S { int a; int b; };
struct T { int n; struct S elts[8]; int m; };

struct S tab[16];
struct T obj;
extern struct S unknown[];

int
array (int c, int i)
{
  return c ? tab[i].a : tab[i].b;
}

int
member_array (int c, int i)
{
  return c ? obj.elts[i].a : obj.elts[i].b;
}

int
unknown_bound (int c, int i)
{
  return c ? unknown[i].a : unknown[i].b;
}

int
behind_pointer (int c, struct T *p, int i)
{
  return c ? p->elts[i].a : p->elts[i].b;
}

/* { dg-final { scan-tree-dump-times "Hoisting adjacent loads" 2 "phiopt2" } } */
