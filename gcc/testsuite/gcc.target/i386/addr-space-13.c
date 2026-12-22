/* Moving a conditional store past the condition used to convert the constant
   offset in its memory reference to a different address space, which isn't a
   constant anymore.  */
/* { dg-do compile { target { ! ia32 } } } */
/* { dg-options "-O2" } */

#define PCP(x) (*(__typeof__ (x) __seg_gs *) (__UINTPTR_TYPE__) &(x))

struct s { int x, y; short h[4]; };
extern struct s __seg_gs a;
extern struct s b;

void
pointer (int __seg_gs *p, int c)
{
  *p += 3;
  if (c)
    *p = 2;
}

void
declared (int c)
{
  a.y += 3;
  if (c)
    a.y = 2;
}

void
converted (int c)
{
  PCP (b.y) += 3;
  if (c)
    PCP (b.y) = 2;
}

void
loop (struct s __seg_gs *p, int c, int n)
{
  for (int i = 0; i < n; i++)
    {
      p[i].h[1] += 6;
      if (p[i].y > c)
	p[i].h[1] = i;
    }
}

/* { dg-final { scan-assembler {%gs:} } } */
/* { dg-final { scan-assembler-not {\n\t(?!lea)[a-z][a-z0-9]*[ \t]+(?![^\n]*%gs:)[^\n]*\(%} } } */
