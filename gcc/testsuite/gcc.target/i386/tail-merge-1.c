/* Tail merging must not turn calls with different calling conventions into
   one call.  */
/* { dg-do run { target { ! ia32 } } } */
/* { dg-options "-O2" } */

int res;

__attribute__((noipa, ms_abi)) void
ms (int x)
{
  res = x;
}

__attribute__((noipa, sysv_abi)) void
sysv (int x)
{
  res = x;
}

typedef void (__attribute__((ms_abi)) *ms_fn) (int);
typedef void (__attribute__((sysv_abi)) *sysv_fn) (int);

__attribute__((noipa)) void
f1 (int c, void *p, int x)
{
  if (c)
    ((ms_fn) p) (x);
  else
    ((sysv_fn) p) (x);
}

__attribute__((noipa)) void
f2 (int c, void *p, int x)
{
  if (c)
    ((sysv_fn) p) (x);
  else
    ((ms_fn) p) (x);
}

int
main (void)
{
  f1 (1, (void *) ms, 1);
  if (res != 1)
    __builtin_abort ();
  f1 (0, (void *) sysv, 2);
  if (res != 2)
    __builtin_abort ();
  f2 (0, (void *) ms, 3);
  if (res != 3)
    __builtin_abort ();
  f2 (1, (void *) sysv, 4);
  if (res != 4)
    __builtin_abort ();
  return 0;
}
