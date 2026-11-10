/* { dg-do run } */
/* { dg-additional-options "-fno-strict-aliasing" } */

/* An index past the one-element array in of e[0] reaches e[1], where the
   elements of in start at another multiple of their size.  Different members
   of two elements of in can therefore overlap: e[0].in[2].x is at byte 16 of
   e, and so is e[1].in[0].y.  */

struct elt { struct { int x, y; } in[1]; int z; };
struct elt e[4];

__attribute__((noipa)) int
global (int i, int j, int k, int l)
{
  e[i].in[j].x = 1;
  e[k].in[l].y = 2;
  return e[i].in[j].x;
}

__attribute__((noipa)) int
through_pointer (struct elt *p, struct elt *q, int j, int l)
{
  p->in[j].x = 1;
  q->in[l].y = 2;
  return p->in[j].x;
}

int
main (void)
{
  if (global (0, 2, 1, 0) != 2 || through_pointer (e, e + 1, 2, 0) != 2)
    __builtin_abort ();
  return 0;
}
