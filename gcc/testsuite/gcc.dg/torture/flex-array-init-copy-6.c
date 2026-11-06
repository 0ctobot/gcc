/* A static copy of a union can end inside of an element of a flexible array
   member.  An element that holds an address can't be cut there.  It can go past
   the end of the copied object when nothing follows, but not when the copy is a
   member of another object.  */
/* { dg-do compile } */
/* { dg-options "-std=gnu11" } */

#define PTR sizeof (int *)

static int g[4];

struct T { int *p; int x; };
struct O { int *q; int y; };
union U { struct T t[]; struct O o; char pad[sizeof (struct T) + PTR]; };
union __attribute__ ((packed)) P { int *p[]; char pad[2 * PTR + 1]; };
struct N { int z; union U u; };

static const union U u = { .t = { { &g[1], 1 }, { &g[2], 2 } } };
static const union P p = { .p = { &g[1], &g[2], &g[3] } };

union U cu = u;
union P cp = p;
struct N n = { 1, u };			/* { dg-error "nested context" } */
union U a[1] = { u };			/* { dg-error "nested context" } */

/* The error is only given once if a designator overrides a part of the
   copy.  */
struct N o = { .u = u, .u.o.y = 5 };	/* { dg-error "nested context" } */

void *
f (void)
{
  static union U s = u;
  return &s;
}
