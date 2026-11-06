/* { dg-do run } */
/* { dg-options "-O2" } */

/* A constant offset past the end of a member leaves nothing of the member, no
   matter how the address of the structure was computed.  A signed index, a
   step to the previous element and container_of() can all go backwards, but
   they come before the address of the member, so they don't bring a pointer
   that's past the end of the member back into it.  */

typedef __SIZE_TYPE__ size_t;

#define container_of(ptr, type, member) \
  ((type *) ((char *) (ptr) - __builtin_offsetof (type, member)))

struct list
{
  struct list *next;
};

struct s
{
  int id;
  struct list l;
  char name[16];
  char other[36];
};

struct s tbl[8];

__attribute__ ((noipa)) size_t
indexed (struct s *t, int i)
{
  char *p = t[i].name;

  p += 18;
  return __builtin_object_size (p, 1);
}

__attribute__ ((noipa)) size_t
previous (struct s *t)
{
  t--;
  char *p = t->name;

  p += 18;
  return __builtin_object_size (p, 1);
}

__attribute__ ((noipa)) size_t
container (struct list *l)
{
  struct s *e = container_of (l, struct s, l);
  char *p = e->name;

  p += 18;
  return __builtin_object_size (p, 1);
}

int
main (void)
{
  if (indexed (tbl, 1) != 0
      || previous (&tbl[1]) != 0
      || container (&tbl[1].l) != 0)
    __builtin_abort ();
  return 0;
}
