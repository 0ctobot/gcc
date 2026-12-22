/* { dg-do run } */
/* { dg-require-alias "" } */

/* Function bodies are folded before the aliases of the unit are resolved.  A
   static const alias has no initializer of its own, which must not be taken
   for an initializer that is zero.  */

struct s { int a, b; };

static const int v = 7;
static const int v_alias __attribute__ ((alias ("v")));

static const int arr[4] = { 1, 2, 3, 4 };
static const int arr_alias[4] __attribute__ ((alias ("arr")));

static const struct s st = { 8, 9 };
static const struct s st_alias __attribute__ ((alias ("st")));

int
main (void)
{
  volatile int i = 2;
  struct s copy = st_alias;

  if (v_alias != 7
      || arr_alias[1] != 2
      || arr_alias[i] != 3
      || st_alias.a != 8
      || copy.b != 9)
    __builtin_abort ();
  return 0;
}
