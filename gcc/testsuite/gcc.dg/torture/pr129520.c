/* PR tree-optimization/129520 */
/* { dg-do run } */

/* The last iteration of both loops computes the index -1U and then leaves the
   loop before it accesses the array.  The accesses of the other iterations
   don't rule out that the index wraps.  */

extern void abort (void);
extern void exit (int);

struct S { char c[500]; } s;
volatile unsigned long long sink;
int total;

/* The last iteration leaves the loop at the exit test.  */

__attribute__((noipa)) int
f (struct S *p)
{
  unsigned ix = 500;
  for (;;)
    {
      unsigned j = ix - 1;
      sink = j;
      if (ix == 0)
	break;
      if (p->c[j])
	return 0;
      ix = j;
    }
  return 1;
}

/* The last iteration ends in a call that doesn't return.  */

__attribute__((noipa)) void
check (void)
{
  if (sink == -1U)
    exit (0);
  if (sink > 499)
    abort ();
}

__attribute__((noipa)) void
g (struct S *p)
{
  unsigned ix = 500;
  for (;;)
    {
      unsigned j = ix - 1;
      sink = j;
      check ();
      total += p->c[j];
      ix = j;
    }
}

int
main (void)
{
  if (f (&s) != 1 || sink != -1U)
    abort ();
  g (&s);
  abort ();
}
