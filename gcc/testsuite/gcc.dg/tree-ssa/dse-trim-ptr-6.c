/* { dg-do run { target int32 } } */
/* { dg-options "-O2 -fdump-tree-dse1-details" } */

/* What's left of each copy or clear isn't a whole number of words, but it's a
   power of two below a word and takes a single store, so DSE trims all of the
   overwritten bytes.  */

struct s { int i[3]; };
struct t { char c[5]; };

__attribute__((noipa)) void
copy_head (char *p, char c)
{
  __builtin_strcpy (p, "?abc");
  p[0] = c;
}

__attribute__((noipa)) void
copy_tail (struct t *p, const char *q, char c)
{
  __builtin_memcpy (p, q, 5);
  p->c[4] = c;
}

__attribute__((noipa)) void
clear_ends (struct s *p, int v)
{
  *p = (struct s) {};
  p->i[0] = v;
  p->i[2] = v;
}

/* Three bytes would take two stores, so this one stays as it is.  */
__attribute__((noipa)) void
copy_three (struct t *p, const char *q, char c)
{
  __builtin_memcpy (p, q, 5);
  p->c[0] = c;
  p->c[1] = c;
}

int
main (void)
{
  char a[6] = "......";
  struct s x = { { -1, -1, -1 } };
  struct t b[2] = { { "....." }, { "....." } };
  struct t d[2] = { { "....." }, { "....." } };
  copy_head (a, 'x');
  if (__builtin_memcmp (a, "xabc\0.", 6))
    __builtin_abort ();
  copy_tail (b, "defgh", 'y');
  if (__builtin_memcmp (b, "defgy.....", 10))
    __builtin_abort ();
  clear_ends (&x, 7);
  if (x.i[0] != 7 || x.i[1] != 0 || x.i[2] != 7)
    __builtin_abort ();
  copy_three (d, "ijklm", 'z');
  if (__builtin_memcmp (d, "zzklm.....", 10))
    __builtin_abort ();
  return 0;
}

/* { dg-final { scan-tree-dump-times "Trimming statement \\(head = 1, tail = 0\\)" 1 "dse1" } } */
/* { dg-final { scan-tree-dump-times "Trimming statement \\(head = 0, tail = 1\\)" 1 "dse1" } } */
/* { dg-final { scan-tree-dump-times "Trimming statement \\(head = 4, tail = 4\\)" 1 "dse1" } } */
/* { dg-final { scan-tree-dump-times "Trimming statement" 3 "dse1" } } */
