/* { dg-do compile } */
/* { dg-options "-O2 -mrtm" } */

/* Another thread can take the lock between the first check and the start of the
   transaction.  As such, the transaction has to check the lock again.  */

int lock;

int
elide_lock (int *counter)
{
  if (lock)
    return 0;

  if (__builtin_ia32_xbegin () != ~0u)
    return 0;

  if (lock)
    __builtin_ia32_xabort (1);

  ++*counter;
  __builtin_ia32_xend ();
  return 1;
}

/* { dg-final { scan-assembler-times "\txabort\t" 1 } } */
