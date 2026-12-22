/* { dg-do compile } */
/* { dg-require-effective-target lto } */
/* { dg-options "-flto" } */

/* The array gets its length from its initializer, and its element type isn't
   its own canonical type.  The canonical type of the array must have reverse
   storage order as well, which only -flto checks.  */

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define REVERSE __attribute__((scalar_storage_order ("big-endian")))
#else
#define REVERSE __attribute__((scalar_storage_order ("little-endian")))
#endif

typedef int elt;
struct REVERSE rev { int n; elt d[]; };
struct rev r = { 3, { 1, 2, 3 } };
