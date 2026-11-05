/* PR middle-end/127457 */
/* { dg-do run } */
/* { dg-options "-O2" } */

/* Inlining puts the string of an -O2 function into -Os functions, which place
   it with less alignment.  Nothing that was folded before the inlining can
   depend on the alignment that an -O2 function would give it.  The strings are
   long enough for x86 to raise their alignment as well.  */

typedef __UINTPTR_TYPE__ uintptr;

#define OS __attribute__((noipa, no_reorder, optimize ("Os")))

static inline __attribute__((always_inline)) uintptr
low (const char **p, int i)
{
  const char *s;
  if (i == 0)
    s = "a string long enough to be word-aligned";
  else if (i == 1)
    s = "another string long enough to be word-aligned";
  else
    s = "the third string long enough to be word-aligned";
  *p = s;
  return (uintptr) s & 7;
}

OS const char *pad (void) { return "x"; }
OS uintptr low0 (const char **p) { return low (p, 0); }
OS uintptr low1 (const char **p) { return low (p, 1); }
OS uintptr low2 (const char **p) { return low (p, 2); }

static void
check (uintptr folded, const char *p)
{
  __asm__ ("" : "+r" (p));
  if (folded != ((uintptr) p & 7))
    __builtin_abort ();
}

int
main (void)
{
  const char *p;
  uintptr l;

  pad ();
  l = low0 (&p);
  check (l, p);
  l = low1 (&p);
  check (l, p);
  l = low2 (&p);
  check (l, p);
  return 0;
}
