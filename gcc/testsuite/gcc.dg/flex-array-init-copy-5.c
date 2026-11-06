/* When an object with data for a flexible array member is copied, the copy can
   end inside of an element.  A designator for a part of the data then has to get
   an error like any other nested one.  */
/* { dg-do compile } */
/* { dg-options "-std=gnu23" } */

struct H { short a, b; };
union __attribute__((packed)) T { struct H d[]; char pad[6]; };
struct N { union T x; int e; };

constexpr union T s1 = { .d = { { 1, 2 }, { 3, 4 }, { 5, 6 } } };
constexpr union T s2 = { .d = { { 1, 2 }, { 0, 0 }, { 5, 6 } } };

struct N n1 = { .x = s1, .x.d[0].a = 7 }; /* { dg-error "flexible array member in a nested context" } */
struct N n2 = { .x = s2, .x.d[1].b = 7 }; /* { dg-error "flexible array member in a nested context" } */

void f (struct N *);

void
g (int i)
{
  struct N n = { .x = s1, .x.d[0].b = i }; /* { dg-error "flexible array member in a nested context" } */
  /* { dg-error "non-static initialization of a flexible array member" "" { target *-*-* } .-1 } */
  f (&n);
}
