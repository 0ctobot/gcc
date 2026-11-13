/* { dg-do run } */
/* { dg-skip-if "mixed endian" { ! { le || be } } } */
/* { dg-options "-O2" } */

/* IPA-CP used to take the value of a member with reverse scalar storage order
   from a constant's initializer as if the member had native order.  A callee
   that reads the bytes of the member as a native integer then got the value
   with its bytes in the wrong order, and the branch that depends on it was
   deleted.  */

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
# define REVERSE "big-endian"
#else
# define REVERSE "little-endian"
#endif

typedef __UINT32_TYPE__ u32;
typedef u32 __attribute__((may_alias)) u32_alias;

struct __attribute__((scalar_storage_order (REVERSE))) pair { u32 a, b; };

static const struct pair constant = { 0x12345678, 5 };
volatile int calls, sink;

__attribute__((noipa)) void
note_call (void)
{
  calls++;
}

__attribute__((noinline)) static int
check (const struct pair *p, int n)
{
  u32 raw = *(const u32_alias *) p;

  for (int i = 0; i < n; i++)
    sink += i;
  if (raw == 0x78563412)
    {
      note_call ();
      return 1;
    }
  return 0;
}

__attribute__((noipa)) int
test (int n)
{
  return check (&constant, n);
}

int
main (void)
{
  if (test (3) != 1 || calls != 1)
    __builtin_abort ();
  return 0;
}
