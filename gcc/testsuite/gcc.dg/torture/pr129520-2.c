/* PR tree-optimization/129520 */
/* { dg-do run } */

/* The last iteration of the loop computes the index -1U and then calls a
   function that doesn't return, so it never stores the result of the call to
   the array.  The stores of the other iterations don't rule out that the index
   wraps.  */

extern void abort (void);
extern void exit (int);

struct R { int a[8]; };
struct S { struct R c[500]; } s;
volatile unsigned long long sink;

__attribute__((noipa)) struct R
f (void)
{
  struct R r = { 0 };
  if (sink == -1U)
    exit (0);
  if (sink > 499)
    abort ();
  return r;
}

__attribute__((noipa)) void
g (struct S *p)
{
  unsigned ix = 500;
  for (;;)
    {
      unsigned j = ix - 1;
      sink = j;
      p->c[j] = f ();
      ix = j;
    }
}

int
main (void)
{
  g (&s);
  abort ();
}
