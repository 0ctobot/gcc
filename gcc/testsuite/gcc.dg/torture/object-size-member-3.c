/* { dg-do run } */
/* { dg-skip-if "object sizes need optimization" { *-*-* } { "-O0" } { "" } } */

/* Two addresses taken through the same pointer can be equal while the members
   that they belong to have different sizes.  Taking the first address must not
   change the size that the second one gets.  */

struct small { int type; char name[16]; int flags; };
struct large { int type; char name[64]; int flags; };
struct table { int n; char mac[4][6]; int flags; };

struct large l;
struct table t;

#define SIZE(p) __builtin_dynamic_object_size (p, 1)

__attribute__((noipa)) void
use (void *p)
{
}

/* Two structures have an array at the same offset.  */

__attribute__((noipa)) __SIZE_TYPE__
large_after_small (void *p)
{
  use (((struct small *) p)->name);
  return SIZE (((struct large *) p)->name);
}

__attribute__((noipa)) __SIZE_TYPE__
small_after_large (void *p)
{
  use (((struct large *) p)->name);
  return SIZE (((struct small *) p)->name);
}

/* The same goes for elements of the two arrays.  */

__attribute__((noipa)) __SIZE_TYPE__
element_of_large (void *p)
{
  use (&((struct small *) p)->name[2]);
  return SIZE (&((struct large *) p)->name[2]);
}

/* An array of arrays starts with its first element.  */

__attribute__((noipa)) __SIZE_TYPE__
array_after_element (struct table *p)
{
  use (&p->mac[0][0]);
  return SIZE (p->mac);
}

__attribute__((noipa)) __SIZE_TYPE__
element_after_array (struct table *p)
{
  use (p->mac);
  return SIZE (&p->mac[0][0]);
}

/* Each of the inner arrays does as well.  */

__attribute__((noipa)) __SIZE_TYPE__
row_after_element (struct table *p, int i)
{
  use (&p->mac[i][0]);
  return SIZE (&p->mac[i]);
}

__attribute__((noipa)) __SIZE_TYPE__
element_after_row (int i)
{
  use (&t.mac[i]);
  return SIZE (&t.mac[i][0]);
}

int
main (void)
{
  if (large_after_small (&l) != 64
      || small_after_large (&l) != 16
      || element_of_large (&l) != 62
      || array_after_element (&t) != 24
      || element_after_array (&t) != 6
      || row_after_element (&t, 1) != 18
      || element_after_row (1) != 6)
    __builtin_abort ();
  return 0;
}
