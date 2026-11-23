/* PR target/127633 */
/* { dg-do run { target sse2_runtime } } */
/* { dg-options "-O2 -fno-tree-slp-vectorize -msse2 -mno-avx512f -mfpmath=sse" } */

typedef double v2df __attribute__ ((vector_size (16)));
struct S { double x; _Float64 y; } s = { 1.0, 2.0 };

/* The loads of S->x and S->y get merged.  Only the second one can alias the
   store to *P, but the merged load must not move ahead of that store either.
   C is unused and keeps the first argument register free.  */
__attribute__ ((noipa)) void
f (v2df *r, struct S *s, _Float64 *p, double c, double a, double b)
{
  *p = a / b;
  *r = (v2df) { s->x, s->y };
}

int
main (void)
{
  v2df r;
  f (&r, &s, &s.y, 0.0, 32.0, 2.0);
  if (r[0] != 1.0 || r[1] != 16.0)
    __builtin_abort ();
  return 0;
}
