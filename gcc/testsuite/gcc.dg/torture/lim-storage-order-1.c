/* { dg-do run } */

/* SRA replaces s.m.v and leaves the field of opposite byte order that's
   copied from it in memory.  Its load and the store of s.m.v have the same
   address, type and size.  LIM must not move them out of the loop as one
   variable, since the load would then get the bytes in the wrong order.  */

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
f (unsigned int n, int c)
{
  unsigned int sum = 0;
  struct from s = {};

  for (int i = 0; i < c; i++)
    {
      struct to t;

      s.m.v = n + i;
      __builtin_memcpy (&t, &s, sizeof t);
      sum += t.m.v;
    }
  return sum;
}

int
main (void)
{
  /* 0x78563412 + 0x79563412.  */
  if (f (0x12345678, 2) != 0xf1ac6824)
    __builtin_abort ();
  return 0;
}
