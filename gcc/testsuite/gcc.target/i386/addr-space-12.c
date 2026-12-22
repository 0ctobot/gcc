/* Whether an access through a segment and an ordinary one overlap can't be
   checked by comparing their addresses.  */
/* { dg-do compile } */
/* { dg-options "-O2" } */

void
f (int __seg_gs *p, int *q, int *r, int n)
{
  for (int i = 0; i < n; i++)
    {
      p[i] = r[i];
      q[i] = 0;
    }
}

/* { dg-final { scan-assembler-not "memset" } } */
