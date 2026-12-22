/* PR tree-optimization/129470 */
/* { dg-do run } */
/* { dg-options "-O2" } */

/* A pointer to a member leads back to the structure around it, whose size is
   already known from the object that the member is in.  Nothing is left at an
   address before that object.  */

#include "builtin-object-size-common.h"

#define KEEP(x) __asm__ volatile ("" : : "g" (x) : "memory")
#define CONTAINER_OF(ptr, type, member) \
  ((type *) ((char *) (ptr) - __builtin_offsetof (type, member)))

struct inner { char x[16]; };
struct nested { int a; struct inner i; };
struct outer
{
  char hdr[16];
  struct inner f;
  struct nested n;
  struct inner arr[2];
  struct inner last;
};

#define SIZE sizeof (struct outer)

static char arena[4096];
static struct outer g1, g2;

__attribute__ ((noipa, alloc_size (1), returns_nonnull)) static void *
obj_alloc (size_t n)
{
  KEEP (n);
  return arena + 1024;
}

/* The size at OFF bytes from the start of the object that P points to member
   MEMBER of.  */
#define SIZE_AT(p, member, off, type) \
  ({ \
    struct outer *o_ = CONTAINER_OF (p, struct outer, member); \
    char *h_ = o_->hdr; \
    KEEP (h_); \
    __builtin_dynamic_object_size (h_ + (off), type); \
  })

#define ONE_OBJECT(name, member, mtype) \
  __attribute__ ((noipa)) static size_t \
  one_##name (size_t n, long off) \
  { \
    struct outer *o = obj_alloc (n); \
    mtype *p = &o->member; \
    KEEP (p); \
    return SIZE_AT (p, member, off, 0); \
  }

#define TWO_OBJECTS(name, member, mtype) \
  __attribute__ ((noipa)) static size_t \
  two_##name (int c, size_t n, long off) \
  { \
    struct outer *o1 = obj_alloc (n); \
    struct outer *o2 = obj_alloc (n + 8); \
    mtype *p = c ? &o1->member : &o2->member; \
    return SIZE_AT (p, member, off, 0); \
  } \
  \
  __attribute__ ((noipa)) static size_t \
  min_##name (int c, size_t n, long off) \
  { \
    struct outer *o1 = obj_alloc (n); \
    struct outer *o2 = obj_alloc (n + 8); \
    mtype *p = c ? &o1->member : &o2->member; \
    return SIZE_AT (p, member, off, 2); \
  } \
  \
  __attribute__ ((noipa)) static size_t \
  two_globals_##name (int c, long off) \
  { \
    mtype *p = c ? &g1.member : &g2.member; \
    return SIZE_AT (p, member, off, 0); \
  }

#define TESTS(name, member, mtype) \
  ONE_OBJECT (name, member, mtype) \
  TWO_OBJECTS (name, member, mtype)

TESTS (hdr, hdr[0], char)
TESTS (f, f, struct inner)
TESTS (nested, n, struct nested)
TESTS (nested_i, n.i, struct inner)
TESTS (arr1, arr[1], struct inner)
TESTS (last, last, struct inner)

/* The same with constant offsets.  */

__attribute__ ((noipa)) static size_t
two_back8 (int c, size_t n)
{
  struct outer *o1 = obj_alloc (n);
  struct outer *o2 = obj_alloc (n);
  struct inner *p = c ? &o1->f : &o2->f;
  return SIZE_AT (p, f, -8, 0);
}

__attribute__ ((noipa)) static size_t
two_back16 (int c, size_t n)
{
  struct outer *o1 = obj_alloc (n);
  struct outer *o2 = obj_alloc (n);
  struct inner *p = c ? &o1->f : &o2->f;
  return SIZE_AT (p, f, -16, 0);
}

/* A static size presumes the most that any of the pointers may have left, but
   none has more left than its whole object.  */

__attribute__ ((noipa)) static size_t
two_static (int c)
{
  struct inner *p = c ? &g1.last : &g2.last;
  struct outer *o = CONTAINER_OF (p, struct outer, last);
  char *h = o->hdr;
  KEEP (h);
  h -= 8;
  return __builtin_object_size (h, 0);
}

/* The size of a parameter only covers what's after it, so the structure around
   it is larger than that.  */

__attribute__ ((noipa, access (read_write, 1, 2))) static size_t
param (struct inner *p, size_t n, long off)
{
  return SIZE_AT (p, f, off, 0);
}

#define CHECK(expr, want) \
  do \
    { \
      size_t got = (expr); \
      if (got != (want)) \
	{ \
	  __builtin_printf ("%s at %ld is %zu, not %zu\n", #expr, off, got, \
			    (want)); \
	  FAIL (); \
	} \
    } \
  while (0)

#define TEST(name) \
  for (long off = -200; off <= (long) SIZE + 8; off += 4) \
    { \
      size_t want = off < 0 || off > (long) SIZE ? 0 : SIZE - off; \
      size_t want8 = off < 0 || off > (long) SIZE + 8 ? 0 : SIZE + 8 - off; \
      CHECK (one_##name (SIZE, off), want); \
      CHECK (two_##name (1, SIZE, off), want); \
      CHECK (two_##name (0, SIZE, off), want8); \
      CHECK (min_##name (1, SIZE, off), want); \
      CHECK (min_##name (0, SIZE, off), want8); \
      CHECK (two_globals_##name (1, off), want); \
    }

int
main (void)
{
  TEST (hdr);
  TEST (f);
  TEST (nested);
  TEST (nested_i);
  TEST (arr1);
  TEST (last);

  if (two_back8 (1, SIZE) != 0)
    FAIL ();
  if (two_back16 (0, SIZE) != 0)
    FAIL ();
  if (two_static (1) > SIZE)
    FAIL ();
  if (param (&g1.f, 1, 0) < 32)
    FAIL ();
  if (param (&g1.f, 1, 8) < 24)
    FAIL ();
  DONE ();
}
