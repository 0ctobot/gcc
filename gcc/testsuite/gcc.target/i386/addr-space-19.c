/* All memory accesses in these loops have to go through the segment, no matter
   if the base of the address is a variable, a pointer that the loop steps, or
   the result of an integer calculation.  */
/* { dg-do compile { target { ! ia32 } } } */
/* { dg-options "-O2" } */

#define PCP(x) (*(__typeof__ (x) __seg_gs *) (__UINTPTR_TYPE__) &(x))

struct s { int x, y; long z; };
extern int __seg_gs a[16];
extern struct s __seg_gs b[16];
extern int c[16];
extern struct s d[16];

int
declared (int n)
{
  int s = 0;
  for (int i = 0; i < n; i++)
    s += a[i];
  return s;
}

void
declared_store (int n)
{
  for (int i = 0; i < n; i++)
    b[i].y = a[i];
}

int
converted (int n)
{
  int s = 0;
  for (int i = 0; i < n; i++)
    s += PCP (c[i]);
  return s;
}

long
converted_fields (int n)
{
  long s = 0;
  for (int i = 0; i < n; i++)
    s += PCP (d[i].x) + PCP (d[i].y) + PCP (d[i].z);
  return s;
}

void
converted_store (int n)
{
  for (int i = 0; i < n; i++)
    PCP (d[i].y) = PCP (c[i]);
}

int
offset (__UINTPTR_TYPE__ off, int n)
{
  int s = 0;
  for (int i = 0; i < n; i++)
    s += *(int __seg_gs *) ((__UINTPTR_TYPE__) &c[i] + off);
  return s;
}

int
pointer (int __seg_gs *p, int n)
{
  int s = 0;
  for (int i = 0; i < n; i++)
    s += p[i];
  return s;
}

void
stepped (int __seg_gs *p, int __seg_gs *q, int n)
{
  do
    *p++ = *q++;
  while (--n);
}

/* { dg-final { scan-assembler {%gs:} } } */
/* { dg-final { scan-assembler-not {\n\t(?!lea)[a-z][a-z0-9]*[ \t]+(?![^\n]*%gs:)[^\n]*\(%} } } */
