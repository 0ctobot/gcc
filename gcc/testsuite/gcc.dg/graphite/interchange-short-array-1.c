/* A variable index into a [0] member array of g[i] reaches the elements of g
   that follow, so all the iterations of both loops can access the same ints.
   Graphite must not reorder them as if g[i].e were separate for each i.  */

#define N 40
#define M 40

struct S { int k; int e[0]; };
struct S g[N + M + 1];
int ref[N + M + 1];

__attribute__((noipa)) void
f (int n, int m)
{
  for (int i = 0; i < n; i++)
    for (int j = 0; j < m; j++)
      g[i].e[j] = g[i].e[j] * 3 + i - j;
}

__attribute__((noipa, optimize ("O0"))) void
f_ref (int n, int m)
{
  for (int i = 0; i < n; i++)
    for (int j = 0; j < m; j++)
      ref[i + j + 1] = ref[i + j + 1] * 3U + i - j;
}

int
main (void)
{
  for (int i = 0; i < N + M + 1; i++)
    g[i].k = ref[i] = 0;
  f (N, M);
  f_ref (N, M);
  for (int i = 0; i < N + M + 1; i++)
    if (g[i].k != ref[i])
      __builtin_abort ();
  return 0;
}
