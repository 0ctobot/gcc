/* Tail merging must not turn calls of the same pointer as functions of
   different types into one call.  */
/* { dg-do run } */

#include <stdarg.h>

struct S { long a[4]; };

long sum;
double val;

__attribute__((noipa)) struct S
ret_struct (int k)
{
  struct S s = { { k, k, k, k } };
  sum += k;
  return s;
}

__attribute__((noipa)) void
ret_void (int k)
{
  sum += k;
}

__attribute__((noipa)) void
f1 (int c, void *p, int k)
{
  if (c)
    ((struct S (*) (int)) p) (k);
  else
    ((void (*) (int)) p) (k);
}

__attribute__((noipa)) void
f2 (int c, void *p, int k)
{
  if (c)
    ((void (*) (int)) p) (k);
  else
    ((struct S (*) (int)) p) (k);
}

__attribute__((noipa)) void
variadic (int k, ...)
{
  va_list ap;
  va_start (ap, k);
  val = va_arg (ap, double);
  va_end (ap);
}

__attribute__((noipa)) void
fixed (int k, double d)
{
  val = d;
}

__attribute__((noipa)) void
g1 (int c, void *p, double d)
{
  if (c)
    ((void (*) (int, ...)) p) (0, d);
  else
    ((void (*) (int, double)) p) (0, d);
}

__attribute__((noipa)) void
g2 (int c, void *p, double d)
{
  if (c)
    ((void (*) (int, double)) p) (0, d);
  else
    ((void (*) (int, ...)) p) (0, d);
}

int
main (void)
{
  f1 (1, (void *) ret_struct, 1);
  f1 (0, (void *) ret_void, 2);
  f2 (0, (void *) ret_struct, 4);
  f2 (1, (void *) ret_void, 8);
  if (sum != 15)
    __builtin_abort ();

  g1 (1, (void *) variadic, 1.0);
  if (val != 1.0)
    __builtin_abort ();
  g1 (0, (void *) fixed, 2.0);
  if (val != 2.0)
    __builtin_abort ();
  g2 (0, (void *) variadic, 3.0);
  if (val != 3.0)
    __builtin_abort ();
  g2 (1, (void *) fixed, 4.0);
  if (val != 4.0)
    __builtin_abort ();
  return 0;
}
