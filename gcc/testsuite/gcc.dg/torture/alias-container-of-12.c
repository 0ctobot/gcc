/* { dg-do run } */
/* { dg-additional-options "-fno-strict-aliasing" } */

/* A link of a list can be a pointer to another link, it can share its place in
   a union with an integer, there can be many other members in front of it, and
   it can be in a flexible array.  A store through the container_of () pointer
   must not be assumed to leave any of these links unchanged.  */

#include <stddef.h>

struct list_head { struct list_head *next, *prev; };
struct hlist_node { struct hlist_node *next, **pprev; };
struct item { long a[40]; struct list_head node; };
struct hitem { long a; long b; struct hlist_node node; };
union raw_head { unsigned long raw[2]; struct list_head list; };
struct table { long n; struct list_head heads[]; };
union table_storage { char bytes[128]; struct table table; };

#define M4(x) int x##0, x##1, x##2, x##3;
#define M16(x) M4 (x##0) M4 (x##1) M4 (x##2) M4 (x##3)
#define M64(x) M16 (x##0) M16 (x##1) M16 (x##2) M16 (x##3)
#define M256(x) M64 (x##0) M64 (x##1) M64 (x##2) M64 (x##3)
struct big { M256 (a) M256 (b) struct list_head list; };
struct big_item { struct big a; long b; struct list_head node; };

#define container_of(ptr, type, member) \
  ((type *) ((char *) (ptr) - offsetof (type, member)))

struct hlist_node node;
union raw_head head;
struct big big;
union table_storage storage;

__attribute__((noipa)) int
pointer_to_link (struct hitem *pos, struct hlist_node **p)
{
  struct hlist_node **old = node.pprev;
  pos->node.pprev = p;
  return node.pprev != old;
}

__attribute__((noipa)) int
union_with_integer (struct item *pos, struct list_head *l)
{
  unsigned long old = head.raw[0];
  pos->node.next = l;
  return head.raw[0] != old;
}

__attribute__((noipa)) int
many_members (struct big_item *pos, struct list_head *l)
{
  struct list_head *old = big.list.next;
  pos->node.next = l;
  return big.list.next != old;
}

__attribute__((noipa)) int
flexible_array (struct item *pos, struct list_head *l)
{
  struct list_head *old = storage.table.heads[2].next;
  pos->node.next = l;
  return storage.table.heads[2].next != old;
}

int
main (void)
{
  if (pointer_to_link (container_of (&node, struct hitem, node),
		       &node.next) != 1
      || union_with_integer (container_of (&head.list, struct item, node),
			     &head.list) != 1
      || many_members (container_of (&big.list, struct big_item, node),
		       &big.list) != 1
      || flexible_array (container_of (&storage.table.heads[2], struct item,
				       node),
			 &storage.table.heads[2]) != 1)
    __builtin_abort ();
  return 0;
}
