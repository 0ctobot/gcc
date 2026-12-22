/* { dg-do compile } */
/* { dg-options "-O2 -march=armv8-a -mno-outline-atomics -mbig-endian" } */

/* LDXP and STLXP both put the word at the lower address, which is the high
   half of a big-endian __int128, into their first register.  When the compare
   and swap fails, the loop stores the value that it loaded, so the registers
   have to be in the same order.  */

__int128
compare_swap (__int128 *p, __int128 oldval, __int128 newval)
{
  return __sync_val_compare_and_swap (p, oldval, newval);
}

/* { dg-final { scan-assembler {\tldxp\t(x[0-9]+), (x[0-9]+), \[x[0-9]+\]\n(?:.*\n)*\tstlxp\tw[0-9]+, \1, \2, \[x[0-9]+\]\n} } } */
