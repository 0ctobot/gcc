/* PR tree-optimization/120780 */
/* { dg-do run } */
/* { dg-options "-O2" } */

/* An offset that's computed from a signed variable can't step back once a
   check has shown that the variable isn't negative, so the size of the member
   stays the limit.  */

typedef __SIZE_TYPE__ size_t;

struct s
{
  long h;
  char label[24];
  char t[200];
};

struct s g;

__attribute__ ((noipa)) void
use (char *p)
{
  (void) p;
}

__attribute__ ((noipa)) size_t
sum (struct s *s, int i)
{
  if (i < 0 || i > 20)
    return 0;

  char *p = s->label + i + 1;

  return __builtin_object_size (p, 1);
}

__attribute__ ((noipa)) size_t
loop (struct s *s, int step, int n)
{
  if (step < 0)
    return 0;

  char *p = s->label;

  while (n--)
    {
      p += step;
      use (p);
    }
  return __builtin_object_size (p, 1);
}

int
main (void)
{
  if (sum (&g, 3) != 24 || loop (&g, 2, 3) != 24)
    __builtin_abort ();
  return 0;
}
