/* A gather can't load from a segment, and neither can the separate loads of
   the elements that replace it.  */
/* { dg-do compile { target { ! ia32 } } } */
/* { dg-options "-O3 -msse2 -mno-avx" } */

#define PCP(x) (*(__typeof__ (x) __seg_gs *) (__UINTPTR_TYPE__) &(x))

extern int c[1024];

int
load (int n)
{
  int s = 0;
  for (int i = 0; i < n; i += 2)
    s += PCP (c[i / 2]);
  return s;
}

int
load_square (int __seg_gs *p, int n)
{
  int s = 0;
  for (int i = 0; i < n; i++)
    s += p[(i * i) & 15];
  return s;
}

/* { dg-final { scan-assembler {%gs:} } } */
/* { dg-final { scan-assembler-not {\n\t(?!lea)[a-z][a-z0-9]*[ \t]+(?![^\n]*%gs:)[^\n]*\(%} } } */
