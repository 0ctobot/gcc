/* PR tree-optimization/129214 */
/* { dg-do run } */

/* The conversion of -1 to _Bool gives 1, which is also what the byte that holds
   the _Bool has to contain.  */

struct S { int b : 1; } s = { -1 };

__attribute__((noipa)) int
f (void)
{
  _Bool x = s.b;
  return *(unsigned char *) &x;
}

int
main (void)
{
  if (f () != 1)
    __builtin_abort ();
  return 0;
}
