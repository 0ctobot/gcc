/* { dg-do run } */
/* { dg-options "" } */

/* An array that gets its length from its initializer must not share its type
   with an array of the other storage order.  */

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define REVERSE __attribute__((scalar_storage_order ("big-endian")))
#else
#define REVERSE __attribute__((scalar_storage_order ("little-endian")))
#endif

struct REVERSE rev { int n; int d[]; };
struct nat { int n; int d[]; };

/* The reversed array comes first.  */
struct rev r3 = { 3, { 1, 2, 3 } };
int x3[] = { 1, 2, 3 };
struct nat n3 = { 3, { 1, 2, 3 } };
int y3[3];

/* The native array comes first.  */
struct nat n4 = { 4, { 1, 2, 3, 4 } };
struct rev r4 = { 4, { 1, 2, 3, 4 } };

/* The element type isn't its own canonical type.  */
typedef int elt;
struct REVERSE rev_elt { int n; elt d[]; };
struct rev_elt e3 = { 3, { 1, 2, 3 } };

__attribute__((noipa)) int
get (int *p, int i)
{
  return p[i];
}

__attribute__((noipa)) int
get_rev (struct rev *p, int i)
{
  return p->d[i];
}

__attribute__((noipa)) void
set (int i, int v)
{
  y3[i] = v;
}

int
main (void)
{
  for (int i = 0; i < 3; i++)
    {
      set (i, i + 1);
      if (get (x3, i) != i + 1
	  || get (n3.d, i) != i + 1
	  || get (y3, i) != i + 1
	  || get_rev (&r3, i) != i + 1
	  || e3.d[i] != i + 1)
	__builtin_abort ();
    }
  for (int i = 0; i < 4; i++)
    if (get (n4.d, i) != i + 1
	|| get_rev (&r4, i) != i + 1)
      __builtin_abort ();
  return 0;
}
