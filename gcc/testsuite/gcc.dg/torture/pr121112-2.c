/* { dg-do run } */
/* { dg-require-ifunc "" } */
/* { dg-require-alias "" } */

/* The leaf attribute of an ifunc symbol doesn't make a call to it access the
   same variables as its resolver.  */

static int s;

static __attribute__ ((noinline)) int
impl (void)
{
  return ++s;
}

static void *
resolve (void)
{
  return impl;
}

int f (void) __attribute__ ((ifunc ("resolve"), leaf));
int g (void) __attribute__ ((alias ("f"), leaf));
static __typeof__ (f) h __attribute__ ((weakref ("f")));

__attribute__ ((noinline)) int
call_f (void)
{
  s = 1;
  f ();
  return s;
}

__attribute__ ((noinline)) int
call_g (void)
{
  s = 1;
  g ();
  return s;
}

__attribute__ ((noinline)) int
call_h (void)
{
  s = 1;
  h ();
  return s;
}

int
main (void)
{
  if (call_f () != 2 || call_g () != 2 || call_h () != 2)
    __builtin_abort ();
  return 0;
}
