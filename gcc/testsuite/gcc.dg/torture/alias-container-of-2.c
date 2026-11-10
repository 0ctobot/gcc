/* { dg-do run } */
/* { dg-additional-options "-fno-strict-aliasing" } */

/* If no entry has a lower or equal priority, find_slot () returns the
   container_of () pointer of the list head, which is a variable and not a
   member of an item.  The callers don't see where the pointer comes from.
   The stores of list_add () through it must not be assumed to leave the
   variable unchanged.  */

#include <stddef.h>

struct list_head { struct list_head *next, *prev; };
struct item { long prio; long data; struct list_head list; };

#define container_of(ptr, type, member) \
  ((type *) ((char *) (ptr) - offsetof (type, member)))
#define list_first_entry(head) container_of ((head)->next, struct item, list)
#define list_last_entry(head) container_of ((head)->prev, struct item, list)

static inline void
list_add (struct list_head *new, struct list_head *prev)
{
  struct list_head *next = prev->next;
  next->prev = new;
  new->next = next;
  new->prev = prev;
  prev->next = new;
}

static __attribute__((noinline)) struct item *
find_slot (struct list_head *head, long prio)
{
  struct item *pos;
  for (pos = list_last_entry (head); &pos->list != head;
       pos = list_last_entry (&pos->list))
    if (pos->prio <= prio)
      break;
  return pos;
}

static struct list_head timers = { &timers, &timers };

/* Return 1 if NEW is the first entry of the list now.  */

__attribute__((noipa)) int
add_to_static (struct item *new)
{
  struct item *first = list_first_entry (&timers);
  struct item *pos = find_slot (&timers, new->prio);
  list_add (&new->list, &pos->list);
  return list_first_entry (&timers) != first;
}

/* The same for a list on the stack that has the entry A.  */

__attribute__((noipa)) int
add_to_local (struct item *a, struct item *new)
{
  struct list_head todo = { &todo, &todo };
  list_add (&a->list, &todo);
  struct item *first = list_first_entry (&todo);
  struct item *pos = find_slot (&todo, new->prio);
  list_add (&new->list, &pos->list);
  return list_first_entry (&todo) != first;
}

int
main (void)
{
  struct item a = { 3 }, b = { 5 }, c = { 1 }, d = { 3 }, e = { 1 }, f = { 7 };
  if (add_to_static (&a) != 1
      || add_to_static (&b) != 0
      || add_to_static (&c) != 1
      || add_to_local (&d, &e) != 1
      || add_to_local (&d, &f) != 0)
    __builtin_abort ();
  return 0;
}
