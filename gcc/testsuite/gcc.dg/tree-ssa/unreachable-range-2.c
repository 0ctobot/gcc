/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-vrp1" } */

/* The checks run on every path from the definition of the variable, so their
   ranges are global and vrp1 can remove them.  */

extern void use (unsigned);
extern int more (void);

void
at_start (unsigned a, unsigned b)
{
  if (a > 7)
    __builtin_unreachable ();
  if (b > 7)
    __builtin_unreachable ();
  use (a);
  use (b);
}

void
after_join (unsigned a, int c)
{
  if (c)
    use (1);
  if (a > 7)
    __builtin_unreachable ();
  use (a);
}

void
two_in_one (unsigned a, unsigned b)
{
  if (a > 7 || b > 7)
    __builtin_unreachable ();
  use (a);
  use (b);
}

void
after_abort (unsigned a, int c)
{
  if (c)
    __builtin_abort ();
  if (a > 7)
    __builtin_unreachable ();
  use (a);
}

void
in_loop (unsigned a)
{
  do
    {
      if (a > 7)
	__builtin_unreachable ();
      use (a);
    }
  while (more ());
}

void
later_in_loop (unsigned a, unsigned b)
{
  do
    {
      if (more ())
	use (1);
      if (a > 7)
	__builtin_unreachable ();
      if (b > 7)
	__builtin_unreachable ();
      use (a);
      use (b);
    }
  while (more ());
}

/* { dg-final { scan-tree-dump-not "__builtin_unreachable" "vrp1" } } */
