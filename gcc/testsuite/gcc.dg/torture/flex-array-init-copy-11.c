/* A static copy can end inside of an element of a flexible array member that
   holds an address.  The element stays whole when the copy isn't a part of
   another object, and the object gets the room for it.  */
/* { dg-do run } */
/* { dg-options "-std=gnu11" } */

#define PTR sizeof (int *)

static int g[4];

struct T { int *p; int x; };
struct __attribute__((aligned (16))) F { int c; struct T d[]; };
struct O { int *q; int y; };
union U { struct T t[]; struct O o; char pad[sizeof (struct T) + PTR]; };
union __attribute__((packed)) P { int *p[]; char pad[2 * PTR + 1]; };

static const struct F f = { 1, { { &g[1], 7 }, { &g[2], 8 }, { &g[3], 9 } } };
static const union U u = { .t = { { &g[1], 1 }, { &g[2], 2 }, { &g[3], 3 } } };
static const union P p = { .p = { &g[1], &g[2], &g[3] } };

int g1 = 11;
struct F cf = f;
int g2 = 12;
union U cu = u;
int g3 = 13;
union P cp = p;
int g4 = 14;

__attribute__((noipa)) void
check (const void *copy, const void *orig, __SIZE_TYPE__ size)
{
  if (__builtin_memcmp (copy, orig, size) != 0)
    __builtin_abort ();
}

__attribute__((noipa)) void
check_guards (int *p1, int *p2, int *p3, int *p4)
{
  if (*p1 != 11 || *p2 != 12 || *p3 != 13 || *p4 != 14
      || g1 != 11 || g2 != 12 || g3 != 13 || g4 != 14)
    __builtin_abort ();
}

int
main (void)
{
  static struct F lf = f;
  static union U lu = u;

  check (&cf, &f, sizeof cf);
  check (&cu, &u, sizeof cu);
  check (&cp, &p, sizeof cp);
  check (&lf, &f, sizeof lf);
  check (&lu, &u, sizeof lu);
  check_guards (&g1, &g2, &g3, &g4);
  if (cf.d[0].p != &g[1] || cu.t[0].p != &g[1] || cp.p[1] != &g[2])
    __builtin_abort ();
  return 0;
}
