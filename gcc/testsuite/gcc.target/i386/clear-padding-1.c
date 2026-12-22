/* { dg-do run } */
/* { dg-options "-O3 -mtune=silvermont" } */

/* The elements of an array in a packed structure aren't aligned.  This tuning
   peels iterations off the loop that clears their padding until it can use
   aligned vector moves, which only works if the alignment is known.  */

struct in { unsigned long long a : 3; };
struct __attribute__ ((packed)) out { unsigned char h; struct in m[1001]; };

__attribute__ ((noipa)) void
clear (struct out *p)
{
  __builtin_clear_padding (p);
}

_Alignas (64) struct out x;

int
main (void)
{
  unsigned char *p = (unsigned char *) &x;

  __builtin_memset (&x, 0xff, sizeof (x));
  clear (&x);
  for (int i = 1; i < sizeof (x); i++)
    if (p[i] != (i % 8 == 1 ? 7 : 0))
      __builtin_abort ();
  return 0;
}
