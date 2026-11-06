/* PR tree-optimization/114206 */
/* The loop optimizers step through an array with an integer that holds the
   address of the current element instead of with a pointer.  This doesn't let
   the program know where the array is located, so the calls after such a loop
   are still tail calls.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-tailc-details" } */

extern int next (int);
extern int kept (int);

int
constant_bound (void)
{
  int a[64], sum = 0;
  for (int i = 0; i < 64; i++)
    a[i] = next (i);
  for (int i = 0; i < 64; i++)
    sum += a[i];
  return kept (sum);
}

int
variable_bound (int n)
{
  int a[64], sum = 0;
  for (int i = 0; i < n; i++)
    a[i] = next (i);
  for (int i = 0; i < n; i++)
    sum += a[i];
  return kept (sum);
}

int
backwards (void)
{
  int a[64], sum = 0;
  for (int i = 63; i >= 0; i--)
    a[i] = next (i);
  for (int i = 63; i >= 0; i--)
    sum += a[i];
  return kept (sum);
}

int
two_arrays (int n)
{
  int a[64], b[64], sum = 0;
  for (int i = 0; i < 64; i++)
    {
      a[i] = next (i);
      b[i] = next (n);
    }
  for (int i = 0; i < 64; i++)
    sum += a[i] * b[63 - i];
  return kept (sum);
}

int
nested (void)
{
  int a[8][8], sum = 0;
  for (int i = 0; i < 8; i++)
    for (int j = 0; j < 8; j++)
      a[i][j] = next (i + j);
  for (int i = 0; i < 8; i++)
    for (int j = 0; j < 8; j++)
      sum += a[j][i];
  return kept (sum);
}

/* { dg-final { scan-tree-dump-times "Found tail call \[^\n\]*kept" 5 "tailc" } } */
