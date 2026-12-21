/* PR tree-optimization/129426 */
/* { dg-do run { target int32plus } } */

/* Both loops compute a CRC of 0 with the same polynomial and initial value, but
   the first one shifts in 16 data bits and the second one only 8.  */

__attribute__((noipa)) unsigned long long
f (unsigned short p)
{
  unsigned long long t1 = p, t2 = p;
  for (int i = 0; i < 16; i++)
    if ((long long) t1 < 0)
      t1 = (t1 << 1) ^ 0xc625082fea73bec5ULL;
    else
      t1 <<= 1;
  for (int i = 0; i < 8; i++)
    if ((long long) t2 < 0)
      t2 = (t2 << 1) ^ 0xc625082fea73bec5ULL;
    else
      t2 <<= 1;
  return t1 ^ t2;
}

int
main (void)
{
  if (f (0x8000) != 0x80800000ULL)
    __builtin_abort ();
  return 0;
}
