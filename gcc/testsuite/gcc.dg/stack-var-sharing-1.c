/* { dg-do compile } */
/* { dg-options "-O2 -fdump-rtl-expand-details" } */

/* The two buffers in each function can share a stack slot.  Their addresses go
   to other functions directly or in memory, and pointers and integers are
   loaded between them.  As far as points-to analysis can tell, some of these
   can hold the address of a buffer, but that alone must not make the buffer
   count as live there.  */

struct iov { void *p; __SIZE_TYPE__ len; };
struct req { __SIZE_TYPE__ len; struct req *next; };
extern int fill (char *, const char **);
extern int submit (struct iov *);
extern void use (__SIZE_TYPE__);

const char *
f1 (void)
{
  const char *err = 0;
  {
    char f1a[256];
    if (fill (f1a, &err))
      return err;
  }
  {
    char f1b[256];
    if (fill (f1b, &err))
      return err;
  }
  return 0;
}

int
f2 (struct req *r)
{
  int ret = 0;
  {
    char f2a[256];
    struct iov v = { f2a, sizeof f2a };
    ret |= submit (&v);
  }
  use (r->next->len);
  {
    char f2b[256];
    struct iov v = { f2b, sizeof f2b };
    ret |= submit (&v);
  }
  use (r->next->len);
  return ret;
}

int
f3 (void)
{
  int ret = 0;
  struct iov v;
  {
    char f3a[256];
    v.p = f3a;
    v.len = sizeof f3a;
    ret |= submit (&v);
  }
  {
    char f3b[256];
    v.p = f3b;
    v.len = sizeof f3b;
    ret |= submit (&v);
  }
  return ret;
}

/* { dg-final { scan-rtl-dump {Partition [0-9]+: size 256[^\n]*\n[^\n]*(f1a\tf1b|f1b\tf1a)} "expand" } } */
/* { dg-final { scan-rtl-dump {Partition [0-9]+: size 256[^\n]*\n[^\n]*(f2a\tf2b|f2b\tf2a)} "expand" } } */
/* { dg-final { scan-rtl-dump {Partition [0-9]+: size 256[^\n]*\n[^\n]*(f3a\tf3b|f3b\tf3a)} "expand" } } */
