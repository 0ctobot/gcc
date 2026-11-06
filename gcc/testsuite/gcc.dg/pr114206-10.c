/* PR tree-optimization/114206 */
/* An integer that holds the address of a local may be moved by an offset and
   checked for equality with another such integer without telling where the
   local is located.  It does tell as soon as the offset leads to some other
   object, the integer can also be a guess of the address, or the comparison
   depends on whether the offset makes the integer wrap.  */
/* { dg-do run } */
/* { dg-require-effective-target lp64 } */
/* { dg-options "-O2" } */

#define NOIPA __attribute__ ((noinline, noclone))
#define RANGE 65536

typedef unsigned long ul;

/* An address near the locals and the address of MAP, neither of which the
   compiler can know about.  */
volatile ul base, map_address;
char map[2 * RANGE];

/* Return which element of MAP got marked.  */
NOIPA ul
marked (void)
{
  for (ul i = 0; i < 2 * RANGE; i++)
    if (map[i])
      {
	map[i] = 0;
	return i;
      }
  return 0;
}

/* Each of these returns whether the local of the innermost invocation has the
   same address as the one of its caller, which is still alive.  */

NOIPA int
as_index (int n, ul prev)
{
  int local = n;
  map[(ul) &local - base + RANGE] = 1;
  ul cur = marked ();
  if (n == 0)
    return cur == prev;
  return as_index (n - 1, cur);
}

NOIPA int
as_pointer (int n, ul prev)
{
  int local = n;
  *(char *) ((ul) &local + (map_address - base) + RANGE) = 1;
  ul cur = marked ();
  if (n == 0)
    return cur == prev;
  return as_pointer (n - 1, cur);
}

NOIPA int
guess (int n, ul prev)
{
  int local = n;
  ul cur = 0, addr = (ul) &local;
  for (ul c = base - RANGE; c < base + RANGE; c += sizeof (int))
    {
      if (addr == (ul) &local)
	cur = c;
      addr = c;
    }
  if (n == 0)
    return cur == prev;
  return guess (n - 1, cur);
}

NOIPA int
wraps (int n, ul prev)
{
  int local = n;
  ul cur = 0;
  for (ul c = base - RANGE; c < base + RANGE; c += sizeof (int))
    if ((ul) &local - c < (ul) &local + 4)
      cur = c;
  if (n == 0)
    return cur == prev;
  return wraps (n - 1, cur);
}

int
main (void)
{
  base = (ul) __builtin_frame_address (0);
  map_address = (ul) map;
  if (as_index (1, 0))
    __builtin_abort ();
  if (as_pointer (1, 0))
    __builtin_abort ();
  if (guess (1, 0))
    __builtin_abort ();
  if (wraps (1, 0))
    __builtin_abort ();
  return 0;
}
