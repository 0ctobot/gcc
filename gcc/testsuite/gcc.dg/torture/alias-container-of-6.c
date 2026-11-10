/* { dg-do run } */
/* { dg-additional-options "-fno-strict-aliasing" } */

/* The container_of () pointer is built from a list head that's an element of
   an array, and the index of the element isn't constant.  The store to a list
   head by name must not be assumed to leave the second load of pos->node.next
   unchanged.  */

#include <stddef.h>

struct list_head { struct list_head *next, *prev; };
struct item { long a; long b; struct list_head node; };
struct bucket { struct list_head list; long lock; };

#define container_of(ptr, type, member) \
  ((type *) ((char *) (ptr) - offsetof (type, member)))

struct list_head heads[4];
struct bucket buckets[4];

__attribute__((noipa)) int
global_array (struct item *pos, int i)
{
  if (!pos)
    pos = container_of (&heads[i], struct item, node);
  struct list_head *first = pos->node.next;
  heads[0].next = &heads[1];
  return first != pos->node.next;
}

__attribute__((noipa)) int
reversed_index (struct item *pos, int i)
{
  if (!pos)
    pos = container_of (&heads[3 - i], struct item, node);
  struct list_head *first = pos->node.next;
  heads[0].next = &heads[2];
  return first != pos->node.next;
}

__attribute__((noipa)) int
member_of_element (struct item *pos, unsigned int i)
{
  if (!pos)
    pos = container_of (&buckets[i].list, struct item, node);
  struct list_head *first = pos->node.next;
  buckets[0].list.next = &heads[1];
  return first != pos->node.next;
}

/* What container_of () subtracts is the size of one element here, and folding
   merges it with the 1 that's added to the index.  */

__attribute__((noipa)) int
next_index (struct item *pos, long i)
{
  if (!pos)
    pos = container_of (&heads[i + 1], struct item, node);
  struct list_head *first = pos->node.next;
  heads[0].next = &heads[3];
  return first != pos->node.next;
}

__attribute__((noipa)) int
pointer_arithmetic (struct item *pos, long i)
{
  if (!pos)
    pos = container_of (heads + (i + 1), struct item, node);
  struct list_head *first = pos->node.next;
  heads[0].next = &heads[1];
  return first != pos->node.next;
}

__attribute__((noipa)) void
init (struct list_head *l)
{
  l[0].next = l[1].next = NULL;
}

__attribute__((noipa)) int
local_array (struct item *pos, unsigned int i)
{
  struct list_head l[2];
  init (l);
  if (!pos)
    pos = container_of (&l[i], struct item, node);
  struct list_head *first = pos->node.next;
  l[0].next = &heads[1];
  return first != pos->node.next;
}

int
main (void)
{
  if (global_array (NULL, 0) != 1
      || reversed_index (NULL, 3) != 1
      || next_index (NULL, -1) != 1
      || pointer_arithmetic (NULL, -1) != 1
      || member_of_element (NULL, 0) != 1
      || local_array (NULL, 0) != 1)
    __builtin_abort ();
  return 0;
}
