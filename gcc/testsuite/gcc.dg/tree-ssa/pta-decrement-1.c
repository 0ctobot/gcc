/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-optimized" } */

/* The loop moves P backwards through BUF, the first member of T.  Points-to
   analysis must not take P for a pointer to anything because of that, since P
   escapes in the call of put, and A1 and A2 would escape with it.  They never
   do, so there's no need to load O[J & 3] again after the call.  */

struct token { char buf[32]; char *name; long len; };

extern void put (const char *, long);
extern int fill (char *);

int
trim (int c, int i, int j)
{
  struct token t;
  int a1[4] = { 0 }, a2[4] = { 1 };
  int *o = c ? a1 : a2;

  t.len = fill (t.buf);
  char *p = t.buf + t.len;
  while (p > t.buf && p[-1] == ' ')
    p--;
  *p = 0;
  o[i & 3] = 3;
  int a = o[j & 3];
  put (p, p - t.buf);
  return a + o[j & 3];
}

/* { dg-final { scan-tree-dump-times "= \\*_\[0-9\]+;" 1 "optimized" } } */
