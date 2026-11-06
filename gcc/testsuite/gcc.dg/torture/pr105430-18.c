/* PR c/105430 */
/* { dg-do run } */
/* { dg-options "-Wno-override-init" } */

/* A const object with a constant braced initializer is used as that list, which
   has to stay as it is for the const object and for its other users when a
   later designator overrides one of its elements.  A run of 65 or more byte
   constants is a single element, which gets split at the overridden byte.  */

typedef unsigned char u8;

#define BYTES \
  1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, \
  21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, \
  39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, \
  57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70

struct S { u8 a[70]; int z; };
struct T { struct S s; int q; };
union U { u8 a[70]; int z; };
struct V { union U u; int q; };

static const struct S def = { { BYTES }, 7 };
static const union U udef = { { BYTES } };

static struct T changed = { .s = def, .s.a[5] = 255 };
static struct T same = { .s = def, .q = 3 };
static struct T range[3] = { [0 ... 2] = { .s = def }, [1].s.a[69] = 255 };

/* Check that A holds the bytes from 1 to 70, except for 255 at AT.  */
static void
check (const u8 *a, int at)
{
  for (int i = 0; i < 70; i++)
    if (a[i] != (i == at ? 255 : i + 1))
      __builtin_abort ();
}

__attribute__ ((noipa)) void
init (struct T *t, struct V *v)
{
  struct T at = { .s = def, .s.a[5] = 255 };
  struct V av = { .u = udef, .u.a[5] = 255 };
  *t = at;
  *v = av;
}

int
main (void)
{
  struct T t;
  struct V v;
  init (&t, &v);
  check (t.s.a, 5);
  check (v.u.a, 5);
  check (changed.s.a, 5);
  check (same.s.a, -1);
  check (range[0].s.a, -1);
  check (range[1].s.a, 69);
  check (range[2].s.a, -1);
  check (def.a, -1);
  check (udef.a, -1);
  if (t.s.z != 7 || changed.s.z != 7 || same.s.z != 7 || range[1].s.z != 7
      || def.z != 7)
    __builtin_abort ();
  return 0;
}
