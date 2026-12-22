/* Loop invariant motion used to give up the address space of a variable that a
   loop accesses in two different ways.  */
/* { dg-do compile { target { ! ia32 } } } */
/* { dg-options "-O2" } */

struct s { int a[4]; int b; };
extern struct s __seg_gs v, w, x;
extern int __seg_gs y;

void
member_first (int n)
{
  for (int i = 0; i < n; i++)
    {
      v.a[1] += i;
      ((int __seg_gs *) &v)[1] ^= 3;
    }
}

void
cast_first (int n)
{
  for (int i = 0; i < n; i++)
    {
      ((int __seg_gs *) &w)[1] ^= i;
      w.a[1] += 3;
    }
}

int
load (int n)
{
  int r = 0;
  for (int i = 0; i < n; i++)
    {
      r += i * ((int __seg_gs *) &x)[2];
      r ^= x.a[2];
    }
  return r;
}

void
scalar (int n)
{
  for (int i = 0; i < n; i++)
    {
      y += i;
      *(unsigned __seg_gs *) &y ^= 3;
    }
}

/* { dg-final { scan-assembler {%gs:} } } */
/* { dg-final { scan-assembler-not {\n\t(?!lea)[a-z][a-z0-9]*[ \t]+(?![^\n]*%gs:)[^\n]*\(%} } } */
