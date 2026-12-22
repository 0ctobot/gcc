/* PR tree-optimization/128744 */
/* { dg-do run } */
/* { dg-additional-options "-O3 -floop-unroll-and-jam -fno-strict-aliasing" } */

/* The store in each of these loop nests hits the same element again in a later
   iteration of the outer loop, but only the values in MAP say so.  Combining
   two iterations of the outer loop must not let the older value win.  */

#define N 8
#define M 40

struct item { int id; int last; };

static unsigned char map[N][M];
static struct item items[64], *table[N][M];
static int elts[64], sums[M];

__attribute__ ((noipa)) void
store_member (struct item *restrict p, unsigned char (*restrict q)[M],
	      int *restrict s)
{
  for (int i = 0; i < N; i++)
    for (int j = 0; j < M; j++)
      {
	p[q[i][j]].last = i;
	s[j] += i;
      }
}

__attribute__ ((noipa)) void
store_element (int *restrict p, unsigned char (*restrict q)[M],
	       int *restrict s)
{
  for (int i = 0; i < N; i++)
    for (int j = 0; j < M; j++)
      {
	p[q[i][j]] = i;
	s[j] += i;
      }
}

__attribute__ ((noipa)) void
store_through_table (struct item *restrict (*restrict p)[M], int *restrict s)
{
  for (int i = 0; i < N; i++)
    for (int j = 0; j < M; j++)
      {
	p[i][j]->last = i;
	s[j] += i;
      }
}

/* Return the value that the last store to element K leaves there.  */

__attribute__ ((noipa, noinline)) int
last_store (int k)
{
  for (int i = N - 1; i >= 0; i--)
    for (int j = 0; j < M; j++)
      if (map[i][j] == k)
	return i;
  return 0;
}

int
main (void)
{
  for (int i = 0; i < N; i++)
    for (int j = 0; j < M; j++)
      {
	map[i][j] = (i * 7 + j * 5) % 23;
	table[i][j] = &items[map[i][j]];
      }

  store_member (items, map, sums);
  store_element (elts, map, sums);
  for (int k = 0; k < 64; k++)
    {
      if (items[k].last != last_store (k) || elts[k] != last_store (k))
	__builtin_abort ();
      items[k].last = 0;
    }

  store_through_table (table, sums);
  for (int k = 0; k < 64; k++)
    if (items[k].last != last_store (k))
      __builtin_abort ();
  return 0;
}
