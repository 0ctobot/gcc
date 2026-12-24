/* PR tree-optimization/129423 */
/* { dg-do run } */

long a[64][4];
long b[64] = { [28] = 7 };
unsigned n = 45, k = 3;

int
main (void)
{
  long t = 0;
  for (int i = 0; i < n; i++)
    if (i < k)
      {
	a[i + 57u][0] = 0;
	a[i + 57u][1] = 0;
	a[i + 57u][2] = 0;
	a[i + 57u][3] = 0;
      }
    else
      t = b[(5u * i) & 63];
  if (t != 7)
    __builtin_abort ();
  return 0;
}
