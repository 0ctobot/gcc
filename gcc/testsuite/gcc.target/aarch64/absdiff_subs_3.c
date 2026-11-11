/* { dg-do compile } */
/* { dg-skip-if "" { *-*-* } { "-mcpu=*" "-march=*" "-mtune=*" } { "" } } */
/* { dg-options "-O3 -mtune=cortex-a76" } */

/* When the difference that matches the compare is the one that's selected if
   the condition is false, early scheduling can leave the compare ahead of
   both subtractions with the opposite one in between.  */

typedef unsigned long long u64;
typedef unsigned int u32;
typedef long long s64;
typedef int s32;

u64
ad64 (u64 a, u64 b)
{
  return a < b ? b - a : a - b;
}

u32
ad32 (u32 a, u32 b)
{
  return a < b ? b - a : a - b;
}

u64
ad64_le (u64 a, u64 b)
{
  return a <= b ? b - a : a - b;
}

s64
ads64 (s64 a, s64 b)
{
  return a < b ? b - a : a - b;
}

s32
ads32 (s32 a, s32 b)
{
  return a < b ? b - a : a - b;
}

/* { dg-final { scan-assembler-times {\tsubs\tx[0-9]+, x[0-9]+, x[0-9]+\n} 3 } } */
/* { dg-final { scan-assembler-times {\tsubs\tw[0-9]+, w[0-9]+, w[0-9]+\n} 2 } } */
/* { dg-final { scan-assembler-not {\tcmp\t} } } */
