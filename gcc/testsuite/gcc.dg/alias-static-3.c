/* No name of these variables has its address taken in the source, but the
   compiler takes the address of one of them itself when it turns the indexing
   in a loop into a pointer that moves along the array.  A store through that
   pointer has to stay visible to a read of the variable's other name.  */
/* { dg-do run } */
/* { dg-options "-O2" } */
/* { dg-require-alias "" } */

#define N 64

static int v1[N];
static int a1[N] __attribute__ ((alias ("v1")));
static int b1[N] __attribute__ ((alias ("v1")));

__attribute__ ((noipa)) int
test1 (int n)
{
  int r = 0;
  for (int i = 0; i < n; i++)
    {
      a1[i] += 5;
      r += b1[N - 1] * 3 + 1;
    }
  return r;
}

struct s { int x[3]; int y; };
static struct s v2[N];
static struct s a2[N] __attribute__ ((alias ("v2")));
static struct s b2[N] __attribute__ ((alias ("v2")));

__attribute__ ((noipa)) int
test2 (int n)
{
  int r = 0;
  for (int i = 0; i < n; i++)
    {
      a2[i].x[0] += 5;
      a2[i].x[1] ^= 3;
      a2[i].y += 7;
      r += b2[N - 1].y * 3 + 1;
    }
  return r;
}

int
main (void)
{
  if (test1 (N) != N + 5 * 3 || test2 (N) != N + 7 * 3)
    __builtin_abort ();
  return 0;
}
