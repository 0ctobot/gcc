/* PR tree-optimization/129039 */
/* { dg-do run } */
/* { dg-additional-options "-fno-tree-ccp -funswitch-loops" } */

/* The unreachable check on sum is only reached when p isn't 0, and off can't be
   0 there.  DOM keeps the check, and unswitching evaluates its condition in
   front of the loop, where p can be 0.  The range of off must not become its
   global range, although off is only used for the check.  */

_Bool sel, flag;
long seen, out, in;

__attribute__((noipa)) void
f (long p, long off, int v, int x)
{
again1:
again2:
  if (p == 0 || flag)
    return;
  if (sel)
    x = in;
  long sum = p + off;
  seen = 1;
  if (sum != 0)
    __builtin_unreachable ();
  out = x;
  switch (v)
    {
    case 1: goto again1;
    case 2: goto again2;
    }
}

int
main (void)
{
  f (0, 0, 0, 0);
  if (seen)
    __builtin_abort ();
  return 0;
}
