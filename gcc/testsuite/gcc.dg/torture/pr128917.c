/* PR tree-optimization/128917 */
/* { dg-do run } */

#define noipa __attribute__ ((noipa))

/* Q has at least 4 characters, but nothing is known about S.  */

noipa int
f1 (int a, const char *s, char *q)
{
  __builtin_memcpy (q, "abcd", 4);
  const char *p = a ? s : q;
  return __builtin_snprintf (0, 0, "%.5s", p) < 4;
}

noipa int
f2 (int a, const char *s, char *q)
{
  __builtin_memcpy (q, "abcd", 4);
  const char *p = a ? q : s;
  return __builtin_snprintf (0, 0, "%6.5s", p) == 6;
}

/* The unknown string is an argument of an inner PHI.  */

noipa int
f3 (int a, const char *s, char *q)
{
  __builtin_memcpy (q, "abcd", 4);
  const char *p = a == 0 ? s : q;
  if (a > 5)
    {
      const char *r = a == 7 ? "abcdefgh" : p;
      return __builtin_snprintf (0, 0, "%.9s", r) < 4;
    }
  return __builtin_snprintf (0, 0, "%.9s", p) < 4;
}

noipa int
f4 (int n, const char *s, char *q)
{
  __builtin_memcpy (q, "abcd", 4);
  const char *p = q;
  for (int i = 0; i < n; i++)
    p = s;
  return __builtin_snprintf (0, 0, "%.9s", p) < 4;
}

noipa int
f5 (int a, const char *s, char *q)
{
  __builtin_memcpy (q, "abcd", 4);
  const char *p = a ? s : q;
  return __builtin_strcmp (p, "ab") == 0;
}

noipa int
f6 (int a, const char *s, char *q)
{
  __builtin_memcpy (q, "abcd", 4);
  const char *p = a ? s : q;
  return __builtin_strlen (p) < 4;
}

int
main (void)
{
  char buf[16] = "xxxxxxxx";

  if (f1 (1, "", buf) != 1 || f1 (0, "", buf) != 0)
    __builtin_abort ();
  if (f2 (0, "a", buf) != 1 || f2 (1, "a", buf) != 1)
    __builtin_abort ();
  if (f3 (0, "a", buf) != 1 || f3 (1, "a", buf) != 0
      || f3 (6, "a", buf) != 0 || f3 (7, "a", buf) != 0)
    __builtin_abort ();
  if (f4 (2, "a", buf) != 1 || f4 (0, "a", buf) != 0)
    __builtin_abort ();
  if (f5 (1, "ab", buf) != 1 || f5 (0, "ab", buf) != 0)
    __builtin_abort ();
  if (f6 (1, "ab", buf) != 1 || f6 (0, "ab", buf) != 0)
    __builtin_abort ();
  return 0;
}
