/* { dg-do compile { target external_musttail } } */
/* { dg-options "-O2 -Wextra" } */

/* The low bits of an address don't lead back to it, so TAKE can't access BUF
   and there's nothing to warn about.  */

int take (int);
void format (char *, int);

int
f (int val)
{
  int n;
  {
    char buf[64];
    format (buf, val);
    n = (__UINTPTR_TYPE__) buf & 63;
  }
  __attribute__((musttail)) return take (n);
}
