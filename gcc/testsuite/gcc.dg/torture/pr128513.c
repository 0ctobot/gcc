/* PR rtl-optimization/128513 */
/* { dg-do run { target int128 } } */

#define NOIPA __attribute__((noipa))

struct A { __int128 x : 99; };
struct B { __int128 x : 65; };
struct C { unsigned __int128 x : 99; };

NOIPA __int128
f1 (__int128 v, int n)
{
  struct A s;
  s.x = (v << n) & ~1;
  return s.x;
}

NOIPA long long
f2 (__int128 v, int n)
{
  struct A s;
  s.x = (v << n) & ~1;
  return s.x >> 64;
}

NOIPA __int128
f3 (__int128 v)
{
  struct A s;
  s.x = v & -4096;
  return s.x;
}

NOIPA __int128
f4 (__int128 v)
{
  struct B s;
  s.x = v & (-1LL << 62);
  return s.x;
}

/* The bits above the bit-field have to be cleared here.  */
NOIPA __int128
f5 (__int128 v)
{
  struct C s;
  s.x = v & -4096;
  return s.x;
}

/* The sign extension isn't needed for these bits.  */
NOIPA unsigned long long
f6 (__int128 v)
{
  struct A s;
  s.x = v;
  return s.x & -4096;
}

int
main ()
{
  __int128 one = 1;
  __int128 v = (one << 98) | 0x12345;

  if (f1 ((__int128) 0x400000001LL << 32, 32) != -(one << 98) + (one << 64))
    __builtin_abort ();
  if (f2 ((__int128) 0x400000001LL << 32, 32) != -(1LL << 34) + 1)
    __builtin_abort ();
  if (f3 (v) != -(one << 98) + 0x12000)
    __builtin_abort ();
  if (f4 (one << 64) != -(one << 64))
    __builtin_abort ();
  if (f5 (v | (one << 100)) != (one << 98) + 0x12000)
    __builtin_abort ();
  if (f6 (v) != 0x12000)
    __builtin_abort ();
  return 0;
}
