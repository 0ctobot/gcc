/* The store to g[i].e[j] is the only access to g, and different iterations
   write to the same int.  Graphite must keep them in order even though there's
   no second reference to compare the store with.  */

#define N 40
#define M 40

struct S { int k; int e[0]; };
struct S g[N + M + 1];
int ref[N + M + 1];
int sum[M];

__attribute__((noipa)) void
f (int n, int m)
{
  for (int i = 0; i < n; i++)
    for (int j = 0; j < m; j++)
      {
	g[i].e[j] = i + 1;
	sum[j] += i;
      }
}

__attribute__((noipa, optimize ("O0"))) void
f_ref (int n, int m)
{
  for (int i = 0; i < n; i++)
    for (int j = 0; j < m; j++)
      ref[i + j + 1] = i + 1;
}

int
main (void)
{
  f (N, M);
  f_ref (N, M);
  for (int i = 0; i < N + M + 1; i++)
    if (g[i].k != ref[i])
      __builtin_abort ();
  return 0;
}
