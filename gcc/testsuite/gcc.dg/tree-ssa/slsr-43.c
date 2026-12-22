/* { dg-do compile { target lp64 } } */
/* { dg-options "-O2 -fdump-tree-slsr" } */

/* The three references are below &q->a[i], and I - 3 is a big positive number
   if I is unsigned.  None of them needs another base pointer than q + i * 4,
   just like with a signed I.  */

struct S { int a[64]; };

int
foo (struct S *q, unsigned long i)
{
  return q->a[i - 3] * q->a[i - 2] + q->a[i - 1];
}

/* { dg-final { scan-tree-dump-times { \+ -(?:12|8|4)B\]} 3 "slsr" } } */
