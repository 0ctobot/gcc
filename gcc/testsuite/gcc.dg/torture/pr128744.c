/* PR tree-optimization/128744 */
/* { dg-do run } */
/* { dg-additional-options "-O3 -floop-unroll-and-jam" } */

int a[20], b[48];

__attribute__((noipa)) void
foo (void)
{
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 20; j++)
      {
	a[j]++;
	b[2 * i + 2 * j] = i;
      }
}

int
main (void)
{
  foo ();
  if (b[2] != 1 || b[0] != 0 || b[44] != 3)
    __builtin_abort ();
  return 0;
}
