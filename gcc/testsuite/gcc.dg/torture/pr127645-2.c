/* { dg-do run } */
/* { dg-additional-options "-fstrict-aliasing" } */

/* The memory can get a new dynamic type between a store of a _Bool and a
   conditional one.  It holds the bytes of the other type then, which the sunk
   store has to preserve.  */

int g;

__attribute__((noipa)) int
test_const (void *p, int c, _Bool d, unsigned char *q)
{
  *(_Bool *) p = d;
  g = *q;
  *(short *) p = 0x5555;
  if (c)
    *(_Bool *) p = 1;
  return *(unsigned char *) p == 0x55;
}

__attribute__((noipa)) int
test_ssa (void *p, int c, _Bool d, unsigned char *q, _Bool e, short s)
{
  *(_Bool *) p = d;
  g = *q;
  *(short *) p = s;
  if (c)
    *(_Bool *) p = e;
  return *(unsigned char *) p == 0x55;
}

int
main (void)
{
  short *p = __builtin_malloc (sizeof (short));
  if (!test_const (p, 0, 1, (unsigned char *) p)
      || test_const (p, 1, 1, (unsigned char *) p)
      || !test_ssa (p, 0, 1, (unsigned char *) p, 1, 0x5555)
      || test_ssa (p, 1, 1, (unsigned char *) p, 1, 0x5555))
    __builtin_abort ();
  __builtin_free (p);
  return 0;
}
