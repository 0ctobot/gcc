/* An access to a struct type with the may_alias attribute isn't bound by strict
   aliasing.  It can partially overlap another struct of the same type.  */
/* { dg-do run { target int32plus } } */

struct __attribute__((may_alias)) pair { int x; int y; };
struct __attribute__((packed, may_alias)) packed_pair { int x; short y; };

/* The x that's stored here can be the y that a later iteration loads.  */

__attribute__((noipa)) void
forward (char *p, char *p2, int k)
{
  for (int i = 0; i < 64; i++)
    {
      struct pair *q = (struct pair *) (p + 8 * (long) i);
      struct pair *r = (struct pair *) (p2 + 8 * (long) i);
      r->x = q->y + k;
    }
}

/* The second struct starts U bytes after the first one.  */

__attribute__((noipa)) long
accumulate (char *p, long u, int k)
{
  long sum = 0;
  for (int i = 0; i < 8; i++)
    {
      struct packed_pair *q = (struct packed_pair *) (p + 8 * (long) i);
      q->x += k;
      sum += q->y;
      q = (struct packed_pair *) (p + 8 * (long) i + u);
      q->x += k;
      sum += q->y;
    }
  return sum;
}

static int a[300], b[64];

int
main (void)
{
  forward ((char *) a, (char *) a + 12, 1);
  for (int i = 0; i < 64; i++)
    if (a[2 * i + 3] != i + 1)
      __builtin_abort ();

  /* Each y is loaded before the x of another struct that overlaps it is
     increased.  */
  long expected = 0;
  for (int i = 0; i < 8; i++)
    {
      b[2 * i + 1] = 7 * i;
      b[2 * i + 2] = 10 * i;
      expected += 7 * i + 10 * i;
    }
  if (accumulate ((char *) b, 4, 1) != expected)
    __builtin_abort ();
  return 0;
}
