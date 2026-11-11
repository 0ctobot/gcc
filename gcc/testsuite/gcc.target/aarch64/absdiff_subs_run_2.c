/* { dg-do run } */
/* { dg-skip-if "" { *-*-* } { "-mcpu=*" "-march=*" "-mtune=*" } { "" } } */
/* { dg-options "-O3 -mtune=cortex-a76" } */

/* Check the absolute differences from absdiff_subs_3.c around the values
   where the compare flips.  */

typedef unsigned long long u64;
typedef unsigned int u32;
typedef long long s64;
typedef int s32;

__attribute__ ((noipa)) u64
ad64 (u64 a, u64 b)
{
  return a < b ? b - a : a - b;
}

__attribute__ ((noipa)) u64
ad64_le (u64 a, u64 b)
{
  return a <= b ? b - a : a - b;
}

__attribute__ ((noipa)) u64
ads64 (s64 a, s64 b)
{
  return a < b ? (u64) b - (u64) a : (u64) a - (u64) b;
}

__attribute__ ((noipa)) u32
ad32 (u32 a, u32 b)
{
  return a < b ? b - a : a - b;
}

__attribute__ ((noipa)) u32
ads32 (s32 a, s32 b)
{
  return a < b ? (u32) b - (u32) a : (u32) a - (u32) b;
}

static const u64 vals[] = {
  0, 1, 2, 0x7ffffffeULL, 0x7fffffffULL, 0x80000000ULL, 0x80000001ULL,
  0xffffffffULL, 0x100000000ULL, 0x7ffffffffffffffeULL,
  0x7fffffffffffffffULL, 0x8000000000000000ULL, 0x8000000000000001ULL,
  0xfffffffffffffffeULL, 0xffffffffffffffffULL
};

int
main (void)
{
  const int n = sizeof (vals) / sizeof (vals[0]);
  for (int i = 0; i < n; i++)
    for (int j = 0; j < n; j++)
      {
	u64 a = vals[i], b = vals[j];
	u32 c = a, d = b;
	u64 x = a - b, y = b - a;
	u32 v = c - d, w = d - c;
	if (ad64 (a, b) != (a > b ? x : y)
	    || ad64_le (a, b) != (a > b ? x : y)
	    || ads64 (a, b) != ((s64) a > (s64) b ? x : y)
	    || ad32 (c, d) != (c > d ? v : w)
	    || ads32 (c, d) != ((s32) c > (s32) d ? v : w))
	  __builtin_abort ();
      }
  return 0;
}
