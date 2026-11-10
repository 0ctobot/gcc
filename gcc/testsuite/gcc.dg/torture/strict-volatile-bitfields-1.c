/* { dg-do run { target int128 } } */
/* { dg-options "-fstrict-volatile-bitfields" } */

/* A constant for a bit-field of a 128-bit type can be wider than a word, even
   if the field isn't.  Only the low word of it gets stored.  */

struct packed { char c; volatile unsigned __int128 m : 64; int k; }
  __attribute__ ((packed));
struct aligned { long long a; volatile unsigned __int128 m : 64; long long b; };

#define VALUE 0x85a2c64625c6ab7aULL

struct packed p[4];
struct aligned q[4];

__attribute__ ((noipa)) void
store_packed (struct packed *s, int n)
{
  for (int i = 0; i < n; i++)
    s[i].m = VALUE;
}

__attribute__ ((noipa)) void
store_aligned (struct aligned *s, int n)
{
  for (int i = 0; i < n; i++)
    s[i].m = VALUE;
}

int
main (void)
{
  __builtin_memset (p, 0x33, sizeof (p));
  __builtin_memset (q, 0x33, sizeof (q));
  store_packed (p, 4);
  store_aligned (q, 4);

  for (int i = 0; i < 4; i++)
    {
      if (p[i].m != VALUE || p[i].c != 0x33 || p[i].k != 0x33333333)
	__builtin_abort ();
      if (q[i].m != VALUE
	  || q[i].a != 0x3333333333333333LL
	  || q[i].b != 0x3333333333333333LL)
	__builtin_abort ();
    }
  return 0;
}
