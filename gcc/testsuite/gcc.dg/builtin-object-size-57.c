/* PR tree-optimization/120780 */
/* { dg-do run } */
/* { dg-options "-O2" } */

/* An offset that comes from a difference can go below the start of a member as
   well when it's kept in a structure or in a variable whose address is taken,
   which can be a parameter as well.  The early object size pass sees only a
   load there, so it can't tell yet that the member's size is no limit.  */

typedef __SIZE_TYPE__ size_t;

struct s
{
  long h;
  char label[24];
  char t[200];
};

struct range
{
  size_t off, len;
};

struct s g;

__attribute__ ((noipa)) size_t
variable (struct s *s, size_t a, size_t b)
{
  size_t off;

  __builtin_sub_overflow (a, b, &off);
  char *p = s->label + off;

  return __builtin_object_size (p, 1);
}

__attribute__ ((noipa)) size_t
structure (struct s *s, size_t a, size_t b)
{
  struct range r = { a - b, 3 };
  char *p = s->label + r.off;

  return __builtin_object_size (p, 1);
}

__attribute__ ((noipa)) size_t
parameter (struct s *s, struct range r)
{
  r.off -= 3;
  char *p = s->label + r.off;

  return __builtin_object_size (p, 1);
}

int
main (void)
{
  struct range r = { 0, 3 };

  /* The pointers are 3 bytes below the member.  */
  if (variable (&g, 1, 4) < 24 + 3 || structure (&g, 1, 4) < 24 + 3
      || parameter (&g, r) < 24 + 3)
    __builtin_abort ();
  return 0;
}
