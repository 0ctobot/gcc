/* { dg-do compile { target lp64 } } */
/* { dg-options "-O2 -fdump-tree-dse1-details" } */

/* DSE leaves a store through a pointer alone if a shorter one isn't better.  */

struct s { int i[8]; };
struct w { int i[2]; };
struct h { short h[2]; };

/* The whole copy can take fewer instructions than its first 24 bytes, since
   vector registers hold 16 bytes on many targets.  */
void
copy_tail (struct s *p, const struct s *q, int v)
{
  __builtin_memcpy (p, q, sizeof *p);
  p->i[6] = v;
  p->i[7] = v;
}

/* This takes one store with and without the overwritten half.  */
void
clear_half (struct h *p, short v)
{
  *p = (struct h) {};
  p->h[0] = v;
}

/* It's the same for this one, but some targets can store a pair of words with
   one instruction, so the overwritten half is trimmed.  */
void
clear_pair (struct w *p, int v)
{
  *p = (struct w) {};
  p->i[0] = v;
}

/* { dg-final { scan-tree-dump-times "Trimming statement" 1 "dse1" } } */
/* { dg-final { scan-tree-dump-times "Trimming statement \\(head = 4, tail = 0\\)" 1 "dse1" } } */
