/* { dg-do run { target lp64 } } */
/* { dg-options "-O2 -fdump-tree-dse1-details" } */

/* The part of each clear or copy that isn't overwritten doesn't have a whole
   number of words, so DSE trims as many whole words as it can.  */

struct s { int i[64]; };
struct t { int i[63]; };

#define STORE5(k) \
  p->i[k] = v; p->i[k + 1] = v; p->i[k + 2] = v; p->i[k + 3] = v; \
  p->i[k + 4] = v;

__attribute__((noipa)) void
clear (struct s *p, int v)
{
  __builtin_memset (p, 0, sizeof *p);
  STORE5 (0) STORE5 (5) STORE5 (10) STORE5 (15) STORE5 (20)
}

__attribute__((noipa)) void
copy_odd_size (struct t *p, const struct t *q, int v)
{
  __builtin_memcpy (p, q, sizeof *p);
  STORE5 (0) STORE5 (5) STORE5 (10) STORE5 (15) STORE5 (20)
  p->i[25] = v;
}

struct s x;
struct t y, z;

int
main (void)
{
  for (int k = 0; k < 64; k++)
    x.i[k] = -1;
  for (int k = 0; k < 63; k++)
    z.i[k] = k + 100;
  clear (&x, 7);
  copy_odd_size (&y, &z, 7);
  for (int k = 0; k < 64; k++)
    if (x.i[k] != (k < 25 ? 7 : 0))
      __builtin_abort ();
  for (int k = 0; k < 63; k++)
    if (y.i[k] != (k < 26 ? 7 : k + 100))
      __builtin_abort ();
  return 0;
}

/* { dg-final { scan-tree-dump-times "Trimming statement \\(head = 96, tail = 0\\)" 1 "dse1" } } */
/* { dg-final { scan-tree-dump-times "Trimming statement \\(head = 104, tail = 0\\)" 1 "dse1" } } */
