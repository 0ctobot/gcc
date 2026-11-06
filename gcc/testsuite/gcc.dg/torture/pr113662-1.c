/* PR tree-optimization/113662 */
/* The addresses in the loop are an object plus START[I] - OLD, so they have
   several pointers in them, and an induction variable for the difference alone
   suits all of them.  It isn't a pointer to any of the objects.  */
/* { dg-do run } */
/* { dg-additional-options "-fno-pie -no-pie" { target pie } } */

struct s { int x, y, z; };
struct s g1[16], g2[16], o[16];

__attribute__ ((noipa)) int
f (struct s *g, struct s *old, struct s *start, int n)
{
  struct s a[16] = { 0 };

  for (long i = n - 1; i >= 0; i--)
    {
      ((struct s *) ((char *) g
		     + ((char *) &start[i + 2] - (char *) old)))->z = i;
      ((struct s *) ((char *) a
		     + ((char *) &start[i + 3] - (char *) old)))->x = i + 71;
      g2[&start[i] - old].z = i;
    }
  return a[6].x;
}

int
main (void)
{
  if (f (g1, o, o, 8) != 74)
    __builtin_abort ();
  return 0;
}
