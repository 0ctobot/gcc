/* When only a bit-field of a copied structure is used, GCC accesses its bytes
   directly.  Adding the address of an element of a per-CPU array to such an
   access used to crash the compiler.  */
/* { dg-do compile { target { ! ia32 } } } */
/* { dg-options "-O2" } */

struct in { int a; unsigned f1 : 3, f2 : 13, f3 : 16; long l; };
struct all { long pad; struct in s[3]; };

int
load (struct all __seg_gs *p, int i)
{
  struct in t = p->s[i];
  return t.f2;
}

void
store (struct all __seg_gs *p, int i, int a)
{
  struct in t = { a, 1, a, 3, 5 };
  p->s[i] = t;
}

int
copy (struct all __seg_gs *p, struct all __seg_gs *q, int i)
{
  struct in t = p->s[i];
  t.f2 += 3;
  q->s[i] = t;
  return t.a;
}

/* { dg-final { scan-assembler {%gs:} } } */
/* { dg-final { scan-assembler-not {\n\t(?!lea)[a-z][a-z0-9]*[ \t]+(?![^\n]*%gs:)[^\n]*\(%} } } */
