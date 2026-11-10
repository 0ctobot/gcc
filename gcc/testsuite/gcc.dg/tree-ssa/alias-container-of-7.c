/* { dg-do compile } */
/* { dg-options "-O2 -fno-strict-aliasing -fdump-tree-optimized" } */

/* The copy of the whole item reads the list head, although the item is larger
   than the variable head, so the store to head.next in front of the copy
   isn't dead.  The offset that container_of () subtracts ends up in the
   access, while the pointer in it points to head itself.  */

struct list_head { struct list_head *next, *prev; };
struct item { long a; long b; struct list_head node; };

#define container_of(ptr, type, member) \
  ((type *) ((char *) (ptr) - __builtin_offsetof (type, member)))

struct list_head head, other;

void
f (int c, struct list_head *o, struct item *copy)
{
  struct list_head *l = c ? &head : o;
  head.next = &other;
  *copy = *container_of (l, struct item, node);
  head.next = 0;
}

/* { dg-final { scan-tree-dump "head.next = &other;" "optimized" } } */
