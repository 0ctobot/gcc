/* The same as interchange-short-array-1.c for a pointer that walks over the
   elements of g.  The pointer moves instead of an array index in p->e.  */

#define N 40
#define M 40

struct S { int k; int e[0]; };
struct S g[N + M + 1];
int ref[N + M + 1];

__attribute__((noipa)) void
f (struct S *base, int n, int m)
{
  for (int i = 0; i < n; i++)
    {
      struct S *p = base + i;
      for (int j = 0; j < m; j++)
	p->e[j] = p->e[j] * 3 + i - j;
    }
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
  f (g, N, M);
  f_ref (N, M);
  for (int i = 0; i < N + M + 1; i++)
    if (g[i].k != ref[i])
      __builtin_abort ();
  return 0;
}
