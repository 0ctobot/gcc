/* { dg-do run } */
/* { dg-require-weak "" } */
/* { dg-require-alias "" } */
/* { dg-additional-sources "const-weakref-1a.c" } */

/* The value of a const weakref isn't known when its target is defined in
   another unit.  That the weakref has no initializer must not be taken for an
   initializer that is zero.  */

struct s { int a, b; };

static const int v_ref __attribute__ ((weakref ("v")));
static const int arr_ref[4] __attribute__ ((weakref ("arr")));
static const struct s st_ref __attribute__ ((weakref ("st")));

/* The same goes for a target in this unit, since function bodies are folded
   before the weakref is resolved.  */
static const int local = 5;
static const int local_ref __attribute__ ((weakref ("local")));

int
main (void)
{
  volatile int i = 2;
  struct s copy = st_ref;

  if (v_ref != 7
      || arr_ref[1] != 2
      || arr_ref[i] != 3
      || st_ref.a != 8
      || copy.b != 9
      || local_ref != 5)
    __builtin_abort ();
  return 0;
}
