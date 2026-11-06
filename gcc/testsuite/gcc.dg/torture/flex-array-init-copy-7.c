/* A copy can end between two elements of a flexible array member that hold
   addresses, and it can end inside of an element if that part of the element is
   known.  An automatic copy can end anywhere since it's read from memory.  */
/* { dg-do run } */
/* { dg-options "-std=gnu11" } */

#define PTR sizeof (int *)

static int g[4];

struct T { int *p; int x; };
struct O { int *q; int y; };
union U2 { struct T t[]; struct O o; char pad[2 * sizeof (struct T)]; };
union U { struct T t[]; struct O o; char pad[sizeof (struct T) + PTR]; };
union __attribute__ ((packed)) Z { int *p[]; char pad[2 * PTR + 1]; };

/* The data starts in the padding at the end of S.  */
struct X { int x; int *p; };
struct __attribute__ ((aligned (32))) S { char c[24]; struct X s[]; };
union W { struct S s; char pad[32]; };

struct N2 { int z; union U2 u; int e; };
struct N { int z; union U u; int e; };
struct NS { int z; struct S s; int e; };
struct NW { int z; union W w; int e; };

static const union U2 u2
  = { .t = { { &g[1], 1 }, { &g[2], 2 }, { &g[3], 3 } } };
static const union U u = { .t = { { &g[1], 1 }, { &g[2], 2 }, { &g[3], 3 } } };
static const union Z z = { .p = { &g[1], &g[2], 0, &g[3] } };
static const struct S s = { "abc", { { 3, &g[1] }, { 4, &g[2] } } };
static const union W w = { .s = s };

union U2 c2 = u2;
int g1 = 11;
struct N2 n2 = { 1, u2, 2 };
struct N2 o2 = { .z = 1, .u = u2, .u.o.y = 5, .e = 2 };
int g2 = 12;
union Z cz = z;
int g3 = 13;
struct NS ns = { 1, s, 2 };
struct NS os = { .z = 1, .s = s, .s.c[0] = 'x', .e = 2 };
int g4 = 14;

__attribute__((noipa)) void
check (const void *copy, const void *orig, __SIZE_TYPE__ size)
{
  char buf[64];
  __builtin_memcpy (buf, orig, size);
  if (__builtin_memcmp (copy, buf, size) != 0)
    __builtin_abort ();
}

__attribute__((noipa)) void
check_w (struct NW *p, char c)
{
  if (p->z != 1 || p->w.s.c[0] != c || p->w.s.c[1] != 'b' || p->e != 2)
    __builtin_abort ();
}

int
main (void)
{
  check (c2.pad, &u2, sizeof c2.pad);
  check (n2.u.pad, &u2, sizeof n2.u.pad);
  check (&cz, &z, sizeof cz);
  if (o2.z != 1 || o2.u.o.q != 0 || o2.u.o.y != 5 || o2.e != 2)
    __builtin_abort ();
  check (&ns.s, &s, sizeof ns.s);
  check (&os.s.c[1], &s.c[1], sizeof os.s - 1);
  if (n2.e != 2 || ns.e != 2 || os.s.c[0] != 'x' || os.e != 2
      || g1 != 11 || g2 != 12 || g3 != 13 || g4 != 14)
    __builtin_abort ();

  union U a = u;
  check (a.pad, &u, sizeof a.pad);
  struct N n = { 1, u, 2 };
  check (n.u.pad, &u, sizeof n.u.pad);
  struct N o = { .z = 1, .u = u, .u.o.y = 5, .e = 2 };
  if (n.z != 1 || n.e != 2 || o.z != 1 || o.u.o.q != 0 || o.u.o.y != 5
      || o.e != 2)
    __builtin_abort ();

  struct NW nw = { 1, w, 2 };
  check_w (&nw, 'a');
  struct NW ow = { .z = 1, .w = w, .w.s.c[0] = 'x', .e = 2 };
  check_w (&ow, 'x');
  return 0;
}
