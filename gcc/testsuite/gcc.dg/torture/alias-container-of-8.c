/* { dg-do run } */
/* { dg-additional-options "-fno-strict-aliasing" } */

/* More ways to get from the address of head to a container_of () pointer: a
   member offset that's only known at run time, and the larger one of two
   pointers, which GCC turns into a MAX_EXPR.  The store to head by name must
   not be assumed to leave the second load of pos->node.next unchanged.  */

#include <stddef.h>

struct list_head { struct list_head *next, *prev; };
struct item { long a; long b; struct list_head node; };

#define container_of(ptr, type, member) \
  ((type *) ((char *) (ptr) - offsetof (type, member)))

struct list_head head, other;

__attribute__((noipa)) int
runtime_offset (struct item *pos, size_t node_offset)
{
  if (!pos)
    pos = (struct item *) ((char *) &head - node_offset);
  struct list_head *first = pos->node.next;
  head.next = &head;
  return first != pos->node.next;
}

__attribute__((noipa)) int
larger_pointer (struct item *pos)
{
  struct item *fake = container_of (&head, struct item, node);
  if (pos < fake)
    pos = fake;
  struct list_head *first = pos->node.next;
  head.next = &other;
  return first != pos->node.next;
}

int
main (void)
{
  if (runtime_offset (NULL, offsetof (struct item, node)) != 1
      || larger_pointer (NULL) != 1)
    __builtin_abort ();
  return 0;
}
