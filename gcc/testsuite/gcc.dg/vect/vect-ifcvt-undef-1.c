/* { dg-do compile } */
/* { dg-require-effective-target vect_int } */
/* { dg-require-effective-target vect_condition } */

/* K is only defined under a condition.  Not every target can do these
   operations on vectors of 64-bit integers, but they have the same operands in
   every iteration and can move in front of the converted loop.  */

typedef unsigned long long u64;

void
modulo (int *restrict out, const int *restrict sel, const u64 *restrict key,
	int have_key, int n)
{
  u64 k;
  if (have_key)
    k = key[0];
  for (int i = 0; i < n; i++)
    out[i] = sel[i] ? k % 255 : 0;
}

void
compare (int *restrict out, const int *restrict sel, const u64 *restrict key,
	 int have_key, int n)
{
  u64 k;
  if (have_key)
    k = key[0];
  for (int i = 0; i < n; i++)
    out[i] = sel[i] ? k > 1000 : 7;
}

/* The product of A[I] and the result of a comparison isn't a reduction.  */

int
sum (const int *restrict a, const u64 *restrict key, int have_key, int n)
{
  u64 k;
  int res = 0;
  if (have_key)
    k = key[0];
  for (int i = 0; i < n; i++)
    if (a[i] > 5 && k > 1000 && a[i] < 90)
      res += a[i];
  return res;
}

/* The loop uses the negation of V, which has no other operand and can move as
   well.  */

int
either (const int *restrict a, const int *restrict sel,
	const u64 *restrict key, int have_key, int n)
{
  _Bool v;
  int res = 0;
  if (have_key)
    v = key[0] > 1000;
  for (int i = 0; i < n; i++)
    {
      int t = a[i];
      if (sel[i] || v)
	res += t;
    }
  return res;
}

/* { dg-final { scan-tree-dump-times "vectorized 1 loops" 4 "vect" } } */
