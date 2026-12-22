/* The dynamic linker can move an exported variable into the executable, while a
   static alias of it still refers to the memory in the shared library.  As
   such, a function that uses one of the names isn't equal to a function that
   uses the other one.  */
/* { dg-do compile { target fpic } } */
/* { dg-require-alias "" } */
/* { dg-options "-O2 -fPIC -fno-semantic-interposition -fdump-ipa-icf-optimized" } */

int array[64];
extern int exported_array[64] __attribute__ ((alias ("array")));
static int local_array[64] __attribute__ ((alias ("array")));

void
add_exported (int n)
{
  for (int i = 0; i < 64; i++)
    exported_array[i] += n;
}

void
add_local (int n)
{
  for (int i = 0; i < 64; i++)
    local_array[i] += n;
}

int single;
extern int exported_single __attribute__ ((alias ("single")));
static int local_single __attribute__ ((alias ("single")));

void
set_exported (int n)
{
  exported_single = n * 3 + 1;
}

void
set_local (int n)
{
  local_single = n * 3 + 1;
}

/* A copy of a constant holds the same values.  */

extern const int constant[8];
const int constant[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
extern const int exported_constant[8] __attribute__ ((alias ("constant")));
static const int local_constant[8] __attribute__ ((alias ("constant")));

int
sum_exported (int n)
{
  int sum = 0;
  for (int i = 0; i < n; i++)
    sum = sum * 3 + exported_constant[i];
  return sum;
}

int
sum_local (int n)
{
  int sum = 0;
  for (int i = 0; i < n; i++)
    sum = sum * 3 + local_constant[i];
  return sum;
}

/* { dg-final { scan-ipa-dump-not "Semantic equality hit:(?:add|set)_" "icf" } } */
/* { dg-final { scan-ipa-dump "Semantic equality hit:sum_" "icf" } } */
