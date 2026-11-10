/* { dg-do compile } */
/* { dg-options "-O2 -fdump-rtl-expand-details" } */

/* The two buffers in each function can share a stack slot.  Each function adds
   up what a pure call returns for its buffers.  The call reads the buffer, so
   its result can't stand in for another call once the buffer's scope has ended,
   and the uses of the sum must not make the buffer count as live.  */

extern void fill (char *);
extern unsigned int sum (const char *, __SIZE_TYPE__) __attribute__ ((pure));

static __attribute__ ((noinline)) __SIZE_TYPE__
length (const char *s)
{
  const char *p = s;
  while (*p)
    p++;
  return p - s;
}

static __attribute__ ((noinline)) __SIZE_TYPE__
size (const char *s)
{
  return __builtin_strlen (s) + 1;
}

static __attribute__ ((noinline)) int
compare (const char *s, const char *t)
{
  return __builtin_memcmp (s, t, 128);
}

__SIZE_TYPE__
f1 (void)
{
  __SIZE_TYPE__ ret;
  {
    char f1a[256];
    fill (f1a);
    ret = __builtin_strlen (f1a);
  }
  {
    char f1b[256];
    fill (f1b);
    ret += __builtin_strlen (f1b);
  }
  return ret;
}

unsigned int
f2 (void)
{
  unsigned int ret;
  {
    char f2a[256];
    fill (f2a);
    ret = sum (f2a, sizeof f2a);
  }
  {
    char f2b[256];
    fill (f2b);
    ret += sum (f2b, sizeof f2b);
  }
  return ret;
}

__SIZE_TYPE__
f3 (void)
{
  __SIZE_TYPE__ ret;
  {
    char f3a[256];
    fill (f3a);
    ret = length (f3a);
  }
  {
    char f3b[256];
    fill (f3b);
    ret += length (f3b);
  }
  return ret;
}

__SIZE_TYPE__
f4 (void)
{
  __SIZE_TYPE__ ret;
  {
    char f4a[256];
    fill (f4a);
    ret = size (f4a);
  }
  {
    char f4b[256];
    fill (f4b);
    ret += size (f4b);
  }
  return ret;
}

int
f5 (void)
{
  int ret;
  {
    char f5a[256];
    fill (f5a);
    ret = compare (f5a, f5a + 128);
  }
  {
    char f5b[256];
    fill (f5b);
    ret += compare (f5b, f5b + 128);
  }
  return ret;
}

/* { dg-final { scan-rtl-dump {Partition [0-9]+: size 256[^\n]*\n[^\n]*(f1a\tf1b|f1b\tf1a)} "expand" } } */
/* { dg-final { scan-rtl-dump {Partition [0-9]+: size 256[^\n]*\n[^\n]*(f2a\tf2b|f2b\tf2a)} "expand" } } */
/* { dg-final { scan-rtl-dump {Partition [0-9]+: size 256[^\n]*\n[^\n]*(f3a\tf3b|f3b\tf3a)} "expand" } } */
/* { dg-final { scan-rtl-dump {Partition [0-9]+: size 256[^\n]*\n[^\n]*(f4a\tf4b|f4b\tf4a)} "expand" } } */
/* { dg-final { scan-rtl-dump {Partition [0-9]+: size 256[^\n]*\n[^\n]*(f5a\tf5b|f5b\tf5a)} "expand" } } */
