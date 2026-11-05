/* PR middle-end/127457 */
/* { dg-do run } */
/* { dg-options "-Os" } */

/* The initializer of the table places the strings with the options of the file,
   so the -O2 functions must not assume the alignment that a string gets when
   it's placed for them.  The strings are long enough for x86 to raise their
   alignment as well.  */

typedef __UINTPTR_TYPE__ uintptr;

const char *const tab[] = {
  "x", "a string long enough to be word-aligned",
  "xxx", "another string long enough to be word-aligned",
  "xx", "the third string long enough to be word-aligned"
};

#define O2 __attribute__((noipa, optimize ("O2")))

O2 uintptr low1 (void) { return (uintptr) tab[1] & 7; }
O2 uintptr low3 (void) { return (uintptr) tab[3] & 7; }
O2 uintptr low5 (void) { return (uintptr) tab[5] & 7; }

int
main (void)
{
  const char *const *volatile t = tab;
  if (low1 () != ((uintptr) t[1] & 7)
      || low3 () != ((uintptr) t[3] & 7)
      || low5 () != ((uintptr) t[5] & 7))
    __builtin_abort ();
  return 0;
}
