/* { dg-do compile } */
/* { dg-options "-O2 -mbig-endian -fdump-tree-optimized" } */

/* A read of the first one or two bytes of a constant 19-bit field.  */

struct S
{
  unsigned char a[5];
  unsigned int f : 19;
  unsigned short g;
} __attribute__ ((packed));

static const struct S s = { { 1, 2, 3, 4, 5 }, 80294, 0x1234 };

int
one_byte (void)
{
  int x;
  __builtin_memcpy (&x, (const char *) &s + 2, sizeof (x));
  return x;
}

int
two_bytes (void)
{
  int x;
  __builtin_memcpy (&x, (const char *) &s + 3, sizeof (x));
  return x;
}

/* 0x03040527 and 0x04052734.  */
/* { dg-final { scan-tree-dump-times "return 50595111;" 1 "optimized" } } */
/* { dg-final { scan-tree-dump-times "return 67446580;" 1 "optimized" } } */
