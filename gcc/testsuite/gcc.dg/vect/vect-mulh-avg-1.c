/* { dg-require-effective-target vect_int } */

/* The high half of a product and the average of two numbers are extended with
   the sign of the operands, but the shift can have the other sign.  */

#include "tree-vect.h"

#define N 64

short sa[N], sb[N];
unsigned short ua[N], ub[N];
signed char sc[N], sd[N];
unsigned char uc[N], ud[N];
long long l[N];
int r[N];

__attribute__ ((noipa)) void
high_short (long long *restrict r, short *restrict a, short *restrict b)
{
  for (int i = 0; i < N; i++)
    {
      unsigned int product = a[i] * b[i];
      unsigned long long wide = product;
      r[i] = wide >> 16;
    }
}

__attribute__ ((noipa)) void
high_ushort (long long *restrict r, unsigned short *restrict a,
	     unsigned short *restrict b)
{
  for (int i = 0; i < N; i++)
    {
      long long product = (int) ((unsigned int) a[i] * b[i]);
      r[i] = product >> 16;
    }
}

__attribute__ ((noipa)) void
high_char (int *restrict r, signed char *restrict a, signed char *restrict b)
{
  for (int i = 0; i < N; i++)
    {
      int product = (unsigned short) (a[i] * b[i]);
      r[i] = product >> 8;
    }
}

__attribute__ ((noipa)) void
high_uchar (int *restrict r, unsigned char *restrict a,
	    unsigned char *restrict b)
{
  for (int i = 0; i < N; i++)
    {
      int product = (short) (a[i] * b[i]);
      r[i] = product >> 8;
    }
}

__attribute__ ((noipa)) void
average (int *restrict r, signed char *restrict a, signed char *restrict b)
{
  for (int i = 0; i < N; i++)
    {
      int sum = (unsigned short) (a[i] + b[i]);
      r[i] = sum >> 1;
    }
}

__attribute__ ((noipa)) void
average_ceil (int *restrict r, signed char *restrict a, signed char *restrict b)
{
  for (int i = 0; i < N; i++)
    {
      int sum = (unsigned short) (a[i] + b[i] + 1);
      r[i] = sum >> 1;
    }
}

int
main (void)
{
  check_vect ();

#pragma GCC novector
  for (int i = 0; i < N; i++)
    {
      sa[i] = i * 1021 - 32000;
      sb[i] = 31000 - i * 947;
      ua[i] = 65535 - i * 811;
      ub[i] = 65000 - i * 377;
      sc[i] = i * 4 - 128;
      sd[i] = 100 - i * 3;
      uc[i] = 255 - i * 3;
      ud[i] = 250 - i * 2;
    }

  high_short (l, sa, sb);
#pragma GCC novector
  for (int i = 0; i < N; i++)
    if (l[i] != (long long) ((unsigned int) (sa[i] * sb[i]) / 0x10000))
      abort ();

  high_ushort (l, ua, ub);
#pragma GCC novector
  for (int i = 0; i < N; i++)
    if (l[i] != ((int) ((unsigned int) ua[i] * ub[i])) >> 16)
      abort ();

  high_char (r, sc, sd);
#pragma GCC novector
  for (int i = 0; i < N; i++)
    if (r[i] != (unsigned short) (sc[i] * sd[i]) / 0x100)
      abort ();

  high_uchar (r, uc, ud);
#pragma GCC novector
  for (int i = 0; i < N; i++)
    if (r[i] != ((short) (uc[i] * ud[i])) >> 8)
      abort ();

  average (r, sc, sd);
#pragma GCC novector
  for (int i = 0; i < N; i++)
    if (r[i] != (unsigned short) (sc[i] + sd[i]) / 2)
      abort ();

  average_ceil (r, sc, sd);
#pragma GCC novector
  for (int i = 0; i < N; i++)
    if (r[i] != (unsigned short) (sc[i] + sd[i] + 1) / 2)
      abort ();
}
