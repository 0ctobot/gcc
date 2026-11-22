/* { dg-do run } */
/* { dg-skip-if "mixed endian" { ! { le || be } } } */
/* { dg-options "-O2" } */

/* IPA-SRA used to replace a member with reverse scalar storage order with the
   constant that IPA-CP found for its bytes, without swapping them.  */

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
# define REVERSE "big-endian"
#else
# define REVERSE "little-endian"
#endif

typedef __UINT32_TYPE__ u32;
typedef u32 __attribute__((may_alias)) u32_alias;

struct __attribute__((scalar_storage_order (REVERSE))) word { u32 v; };
struct __attribute__((scalar_storage_order (REVERSE))) big
{
  u32 a, b;
  long pad[6];
};

volatile int sink;

__attribute__((noinline)) static u32
read_word (const struct word *p)
{
  return p->v;
}

__attribute__((noinline)) static u32
read_big (struct big s, int n)
{
  for (int i = 0; i < n; i++)
    sink += i;
  return s.b;
}

__attribute__((noipa)) u32
by_reference (void)
{
  struct word w;
  *(u32_alias *) &w = 0x12345678;
  return read_word (&w);
}

__attribute__((noipa)) u32
by_value (int n)
{
  struct big s;
  ((u32_alias *) &s)[1] = 0x12345678;
  return read_big (s, n);
}

int
main (void)
{
  if (by_reference () != 0x78563412)
    __builtin_abort ();
  if (by_value (2) != 0x78563412)
    __builtin_abort ();
  return 0;
}
