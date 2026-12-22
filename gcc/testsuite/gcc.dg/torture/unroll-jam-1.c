/* { dg-do run } */
/* { dg-additional-options "-O3 -floop-unroll-and-jam" } */

/* The last store through LAST in the original order is the one for i == 3 and
   j == 5.  Combining two iterations of the outer loop must not run the one for
   i == 2 and j == 30 after it.  */

#define N 8
#define M 40

static unsigned char hit[N][M];
static int sums[M];

__attribute__ ((noipa)) void
last_hit (int *last)
{
  for (int i = 0; i < N; i++)
    for (int j = 0; j < M; j++)
      {
	if (hit[i][j])
	  *last = i * 100 + j;
	sums[j] += i;
      }
}

struct pair { int a, b; };

__attribute__ ((noipa)) void
last_pair (struct pair *last, struct pair (*p)[M])
{
  for (int i = 0; i < N; i++)
    for (int j = 0; j < M; j++)
      {
	if (hit[i][j])
	  *last = p[i][j];
	sums[j] += i;
      }
}

int
main (void)
{
  static struct pair pairs[N][M];
  struct pair last_p = { -1, -1 };
  int last = -1;

  for (int i = 0; i < N; i++)
    for (int j = 0; j < M; j++)
      pairs[i][j].a = i, pairs[i][j].b = j;
  hit[2][30] = 1;
  hit[3][5] = 1;

  last_hit (&last);
  last_pair (&last_p, pairs);
  if (last != 305 || last_p.a != 3 || last_p.b != 5)
    __builtin_abort ();
  return 0;
}
