/* The data of a flexible array member keeps the reverse storage order of its
   struct when a copy ends in front of some of the data.  */
/* { dg-do run } */
/* { dg-require-effective-target int32 } */
/* { dg-options "-std=gnu11 -Wno-scalar-storage-order" } */

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define REVERSE __attribute__((scalar_storage_order ("big-endian")))
#else
#define REVERSE __attribute__((scalar_storage_order ("little-endian")))
#endif

struct REVERSE __attribute__((aligned (16))) I { char c; int d[]; };
struct REVERSE __attribute__((aligned (16))) D
{
  char c;
  double d[] __attribute__((aligned (8)));
};
struct REVERSE E { short a; int b; };
struct REVERSE __attribute__((aligned (16))) S { char c; struct E d[]; };
struct N { int z; struct I i; struct D d; int e; };

static const struct I i0
  = { 1, { 0x01020304, 0x05060708, 0x090a0b0c, 0x0d0e0f10 } };
static const struct D d0 = { 1, { 1.5, 2.5 } };

/* A copy ends inside of the second element.  */
static const struct S s0
  = { 1, { { 0x0102, 0x03040506 }, { 0x0708, 0x090a0b0c } } };

struct I i1 = i0;
struct D d1 = d0;
int g1 = 11;
struct S s1 = s0;
int g2 = 12;
struct N n1 = { 1, i0, d0, 2 };

__attribute__((noipa)) void
check (const void *copy, const void *orig, __SIZE_TYPE__ size)
{
  if (__builtin_memcmp (copy, orig, size) != 0)
    __builtin_abort ();
}

__attribute__((noipa)) void
check_values (const struct I *i, const struct D *d, const struct S *s)
{
  if (i->d[0] != 0x01020304 || i->d[1] != 0x05060708 || d->d[0] != 1.5
      || s->d[0].a != 0x0102 || s->d[0].b != 0x03040506)
    __builtin_abort ();
}

int
main (void)
{
  check (&i1, &i0, sizeof i1);
  check (&d1, &d0, sizeof d1);
  check (&s1, &s0, sizeof s1);
  check (&n1.i, &i0, sizeof n1.i);
  check (&n1.d, &d0, sizeof n1.d);
  check_values (&i0, &d0, &s0);
  check_values (&i1, &d1, &s1);
  check_values (&n1.i, &n1.d, &s1);
  if (g1 != 11 || g2 != 12 || n1.z != 1 || n1.e != 2)
    __builtin_abort ();
  return 0;
}
