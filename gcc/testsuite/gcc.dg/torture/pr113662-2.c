/* PR tree-optimization/113662 */
/* The store's address is A plus an offset, and the offset is the difference of
   two pointers into O.  The address of O is a constant without PIC, but it must
   not become the base of the store.  */
/* { dg-do run } */
/* { dg-additional-options "-fno-pie -no-pie" { target pie } } */

static int o[16];

__attribute__ ((noipa)) int
f (int *old, int n)
{
  int a[16] = { 0 };
  int *p = o + 1;

  a[3] = 1;
  for (int i = 0; i < n; i++, p++)
    *(int *) ((char *) a + ((char *) p - (char *) old)) = i + 6;
  return a[3];
}

int
main (void)
{
  if (f (o, 8) != 8)
    __builtin_abort ();
  return 0;
}
