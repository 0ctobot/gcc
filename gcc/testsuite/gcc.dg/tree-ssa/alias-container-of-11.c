/* { dg-do compile } */
/* { dg-options "-O2 -fno-strict-aliasing -fdump-tree-optimized" } */

/* The pointer that container_of () builds from the address of a list head can
   point below the variable that the list head is in, but only the links in the
   variable are accessed through it.  Therefore, the stores to P->A don't
   change LIMIT and QUEUE.LIMIT, and each loop has to become a memset ().  */

struct list_head { struct list_head *next, *prev; };
struct s { long n[4]; int a[64]; };

extern int limit;
extern struct { struct list_head entries; int limit; } queue;

void
f (struct s *p)
{
  for (int i = 0; i < limit; i++)
    p->a[i] = 0;
}

void
g (struct s *p)
{
  for (int i = 0; i < queue.limit; i++)
    p->a[i] = 0;
}

/* { dg-final { scan-tree-dump-times "__builtin_memset" 2 "optimized" } } */
