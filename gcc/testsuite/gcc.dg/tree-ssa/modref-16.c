/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-modref1 -fdump-tree-optimized" } */

/* A length and the outcome of a comparison don't hold the address of the string
   or buffer, and neither does a value that's computed from them.  Storing such a
   value doesn't let the address of buf escape, so g can't change buf.  */

extern int i, n;
extern const char *t;
extern void g (void);

static __attribute__((noinline)) int
size (const char *s)
{
  return __builtin_strlen (s) + 1;
}

static __attribute__((noinline)) int
bounded_size (const char *s)
{
  return __builtin_strnlen (s, 8) + 1;
}

static __attribute__((noinline)) int
compare (const char *s, const char *t)
{
  return __builtin_memcmp (s, t, 8);
}

int
f1 (int c)
{
  char buf[16] = { c, c, c };
  buf[i & 7] = 0;
  n = size (buf);
  buf[0] = 'a';
  g ();
  return buf[0];
}

int
f2 (int c)
{
  char buf[16] = { c, c, c };
  buf[i & 7] = 0;
  n = bounded_size (buf);
  buf[0] = 'a';
  g ();
  return buf[0];
}

int
f3 (int c)
{
  char buf[16] = { c, c, c };
  buf[i & 7] = 0;
  n = compare (buf, t);
  buf[0] = 'a';
  g ();
  return buf[0];
}

/* { dg-final { scan-tree-dump-times "parm 0 flags:\[^\n\]* not_returned_directly" 3 "modref1" } } */
/* { dg-final { scan-tree-dump-times "parm 1 flags:\[^\n\]* not_returned_directly" 1 "modref1" } } */
/* { dg-final { scan-tree-dump-times "return 97;" 3 "optimized" } } */
