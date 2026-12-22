/* { dg-do run } */
/* { dg-options "-O2" } */

/* SRA replaces s.m.v and leaves the field of opposite byte order that's
   copied from it in memory.  Its load must not be taken for one of the value
   that was just stored, which has the same address, type and size.  */

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define OPPOSITE "big-endian"
#else
#define OPPOSITE "little-endian"
#endif

struct __attribute__((scalar_storage_order (OPPOSITE))) reverse
{
  unsigned int v, w;
};
struct native { unsigned int v, w; };
struct from { struct native m; unsigned int k; };
struct to { struct reverse m; unsigned int k; };

__attribute__((noipa)) unsigned int
f (unsigned int n)
{
  struct from s = {};
  struct to t;
  s.m.v = n;
  __builtin_memcpy (&t, &s, sizeof t);
  return t.m.v;
}

int
main (void)
{
  if (f (0x12345678) != 0x78563412)
    __builtin_abort ();
  return 0;
}
