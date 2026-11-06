/* { dg-do compile } */
/* { dg-require-effective-target indirect_jumps } */
/* { dg-options "-O2" } */

/* The setjmp call can return a second time with the values that P and I had
   before it, so neither of the two can be used past the statement that sets
   its next value.  The size of Q has to be computed without using them after
   that, or else the compiler crashes when it leaves SSA form.  */

#include <setjmp.h>

typedef __SIZE_TYPE__ size_t;

struct s
{
  int a;
  char m[64];
  int z;
};

extern jmp_buf buf;
extern void use (char *);
extern struct s *next (void);
extern size_t idx (void);
extern void sizes (size_t);

void
f (struct s *e, size_t j, size_t k)
{
  char *p = e->m;
  size_t i = 0;

  if (setjmp (buf))
    use (p + i);
  p = next ()->m;
  i = idx ();
  char *q = p + i;
  use (q);
  p = next ()->m;
  use (p);
  q += j;
  use (q);
  q += k;
  use (q);
  sizes (__builtin_dynamic_object_size (q, 1));
  use (p);
}

void
g (struct s *e, int n)
{
  char *p = e->m;

  if (setjmp (buf))
    use (p);
  p = next ()->m;
  char *q = p;
  for (int i = 0; i < n; i++)
    {
      q += 2;
      use (q);
    }
  p = next ()->m;
  use (p);
  sizes (__builtin_dynamic_object_size (q + 1, 1));
  use (p);
}
