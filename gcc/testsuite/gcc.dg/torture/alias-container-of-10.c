/* { dg-do run } */
/* { dg-additional-options "-fno-strict-aliasing" } */

/* The address of the list head that container_of () is applied to comes from
   memory, a loop computes it or the offset of the list member is only known
   at run time.  In each case, a store through the resulting pointer must not
   be assumed to leave the list head unchanged.  */

#include <stddef.h>

struct list_head { struct list_head *next, *prev; };
struct item { long prio; long b; struct list_head node; };
struct multi { long prio; struct list_head node[4]; };
struct wide { char pad[64]; int *p; };
struct ptrs { long a; int *p[2]; };

#define container_of(ptr, type, member) \
  ((type *) ((char *) (ptr) - offsetof (type, member)))

static struct list_head items = { &items, &items };

/* If no entry has a lower or equal priority, the loop ends with &pos->node
   pointing to the list head, which then becomes the predecessor of the new
   entry.  */

__attribute__((noipa)) int
add_sorted (struct item *new)
{
  struct item *first = container_of (items.next, struct item, node);
  struct item *pos;
  for (pos = container_of (items.prev, struct item, node);
       &pos->node != &items;
       pos = container_of (pos->node.prev, struct item, node))
    if (pos->prio <= new->prio)
      break;
  struct list_head *next = pos->node.next;
  next->prev = &new->node;
  new->node.next = next;
  new->node.prev = &pos->node;
  pos->node.next = &new->node;
  return container_of (items.next, struct item, node) != first;
}

/* The offset of the list member depends on ID.  */

__attribute__((noipa)) int
insert_after (struct multi *n, struct multi *n2, int id)
{
  struct list_head head = { &n->node[id], &n->node[id] };
  struct multi *pos;
  n->node[id].next = n->node[id].prev = &head;
  for (pos = (struct multi *) ((char *) head.next
			       - offsetof (struct multi, node[id]));
       &pos->node[id] != &head;
       pos = (struct multi *) ((char *) pos->node[id].next
			       - offsetof (struct multi, node[id])))
    if (pos->prio > n2->prio)
      break;
  pos->node[id].next = &n2->node[id];
  return head.next == &n2->node[id];
}

/* The end value of the pointer can be computed with integers.  */

__attribute__((noipa)) int
step_down (int n)
{
  int x = 3, y = 4;
  struct ptrs s;
  s.p[1] = &y;
  char *p = (char *) &s.p[1];
  for (int i = 0; i < n; i++)
    p -= 16;
  ((struct wide *) p)->p = &x;
  int *q = s.p[1];
  int old = x;
  *q += 7;
  return x - old;
}

int
main (void)
{
  struct item a = { 3 }, b = { 5 }, c = { 1 };
  if (add_sorted (&a) != 1
      || add_sorted (&b) != 0
      || add_sorted (&c) != 1)
    __builtin_abort ();

  struct multi m = { 1 }, m2 = { 2 };
  if (insert_after (&m, &m2, 2) != 1)
    __builtin_abort ();

  if (sizeof (void *) == 8 && step_down (4) != 7)
    __builtin_abort ();
  return 0;
}
