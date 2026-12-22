/* { dg-do run } */
/* { dg-require-effective-target int32plus } */
/* { dg-require-effective-target ptr32plus } */

/* The address of a variable in a loop doesn't change between iterations.  When
   the loop is unrolled or peeled, the second copy of the variable's scope can
   use the address that the first copy computed, and then it doesn't mention the
   variable.  The variable still has to stay alive during a call at the end of
   the function that reads it.  */

typedef __UINTPTR_TYPE__ uintptr_t;

struct s { int a[8]; };
struct dev { int *cur; int runs; };

int *saved;
uintptr_t saved_int;

__attribute__((noipa)) void
save (int *p, int val)
{
  saved = p;
  *p = val;
}

__attribute__((noipa)) void
save_int (uintptr_t p, int val)
{
  saved_int = p;
  *(int *) p = val;
}

/* Save the address as its distance to BASE.  */
int base[4];

__attribute__((noipa)) void
save_distance (uintptr_t distance, int val)
{
  saved = (int *) ((uintptr_t) base + distance);
  *saved = val;
}

/* The same with the distance in the other direction.  */
__attribute__((noipa)) void
save_distance_to_base (uintptr_t distance, int val)
{
  saved = (int *) ((uintptr_t) base - distance);
  *saved = val;
}

/* Save the address P that's passed as its low byte and as LOW - P.  */
__attribute__((noipa)) void
save_low_byte (uintptr_t low, uintptr_t distance, int val)
{
  saved = (int *) (low - distance);
  *saved = val;
}

/* Save the address P that's passed as P / 2 - P.  P is even.  */
__attribute__((noipa)) void
save_half (uintptr_t distance, int val)
{
  saved = (int *) (distance * -2);
  *saved = val;
}

/* Save the address that's passed in two halves.  */
__attribute__((noipa)) void
save_halves (unsigned int high, unsigned int low, int val)
{
  saved = (int *) (((uintptr_t) high << 16 << 16) | low);
  *saved = val;
}

/* The same with the bytes of both halves swapped.  */
__attribute__((noipa)) void
save_swapped (unsigned int high, unsigned int low, int val)
{
  save_halves (__builtin_bswap32 (high), __builtin_bswap32 (low), val);
}

/* Save the address that's passed in single bytes.  The upper 16 bits of a
   64-bit address are the same as in the address of this function's frame.  */
__attribute__((noipa)) void
save_bytes (unsigned int b5, unsigned int b4, unsigned int b3, unsigned int b2,
	    unsigned int b1, unsigned int b0, int val)
{
  uintptr_t frame = (uintptr_t) __builtin_frame_address (0);
  save_halves (frame >> 24 >> 24 << 16 | b5 << 8 | b4,
	       b3 << 24 | b2 << 16 | b1 << 8 | b0, val);
}

/* Save the address that's passed eight bits at a time, starting with the low
   bits.  */
int steps;

__attribute__((noipa)) void
save_next (unsigned int bits, int val)
{
  static uintptr_t p;
  p |= (uintptr_t) bits << steps * 8;
  if (++steps == sizeof (p))
    {
      saved = (int *) p;
      *saved = val;
      steps = p = 0;
    }
}

__attribute__((noipa)) void
fill (char *buf, int len)
{
  for (int i = 0; i < len; i++)
    buf[i] = 0x5a;
}

__attribute__((noipa)) int
load (void)
{
  char buf[1024];
  fill (buf, sizeof (buf));
  return *saved;
}

__attribute__((noipa)) int
load_int (void)
{
  char buf[256];
  fill (buf, sizeof (buf));
  return *(int *) saved_int;
}

__attribute__((noipa)) int
load_dev (struct dev *d)
{
  char buf[256];
  fill (buf, sizeof (buf));
  return *d->cur;
}

__attribute__((const, noipa)) int *
element (struct s *s, int i)
{
  return &s->a[i];
}

__attribute__((noipa)) int
twice (int idx)
{
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      save (&v.a[idx], i + 100);
      if (i == 1)
	return load ();
    }
  return 0;
}

/* The same with an address that a function returned.  */
__attribute__((noipa)) int
twice_call (int idx)
{
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      save (element (&v, idx), i + 100);
      if (i == 1)
	return load ();
    }
  return 0;
}

__attribute__((noipa)) int
many (int idx, int n)
{
  for (int i = 0; ; i++)
    {
      struct s v;
      save (&v.a[idx], i + 100);
      if (i == n)
	return load ();
    }
}

__attribute__((noipa)) int
two_elements (int idx)
{
  for (int i = 0; i < 3; i++)
    {
      struct s v;
      int *p = &v.a[idx];
      save (p, i + 100);
      save (p + 1, i + 101);
      if (i == 2)
	return load ();
    }
  return 0;
}

__attribute__((noipa)) int
in_memory (struct dev *d, int idx)
{
  for (int try = 0; try < 2; try++)
    {
      struct s v;
      d->cur = &v.a[idx];
      save (&v.a[idx], try + 7);
      if (try || d->runs)
	return load_dev (d);
    }
  return 0;
}

/* The address is only used as an integer.  */
__attribute__((noipa)) int
integer (void)
{
  for (int i = 0; i < 2; i++)
    {
      int v;
      save_int ((uintptr_t) &v, i + 5);
      if (i == 1)
	return load_int ();
    }
  return 0;
}

__attribute__((noipa)) int
distance (int idx)
{
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      save_distance ((uintptr_t) &v.a[idx] - (uintptr_t) base, i + 100);
      if (i == 1)
	return load ();
    }
  return 0;
}

__attribute__((noipa)) int
distance_to_base (void)
{
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      save_distance_to_base ((uintptr_t) base - (uintptr_t) &v, i + 100);
      if (i == 1)
	return load ();
    }
  return 0;
}

__attribute__((noipa)) int
distance_to_param (uintptr_t p)
{
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      save_distance_to_base (p - (uintptr_t) &v, i + 100);
      if (i == 1)
	return load ();
    }
  return 0;
}

/* The distance to a part of the address isn't a length.  */
__attribute__((noipa)) int
distance_to_low_byte (void)
{
#pragma GCC unroll 2
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      uintptr_t p = (uintptr_t) &v;
      save_low_byte (p & 0xff, (p & 0xff) - p, i + 100);
      if (i == 1)
	return load ();
    }
  return 0;
}

__attribute__((noipa)) int
distance_to_half (void)
{
#pragma GCC unroll 2
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      uintptr_t p = (uintptr_t) &v;
      save_half (p / 2 - p, i + 100);
      if (i == 1)
	return load ();
    }
  return 0;
}

__attribute__((noipa)) int
halves (int idx)
{
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      uintptr_t p = (uintptr_t) &v.a[idx];
      save_halves (p >> 16 >> 16, p, i + 100);
      if (i == 1)
	return load ();
    }
  return 0;
}

__attribute__((noipa)) int
swapped (void)
{
#pragma GCC unroll 2
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      uintptr_t p = (uintptr_t) &v;
      save_swapped (__builtin_bswap32 (p >> 16 >> 16), __builtin_bswap32 (p),
		    i + 100);
      if (i == 1)
	return load ();
    }
  return 0;
}

__attribute__((noipa)) int
bytes (void)
{
#pragma GCC unroll 2
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      uintptr_t p = (uintptr_t) &v;
      save_bytes (p >> 20 >> 20 & 0xff, p >> 16 >> 16 & 0xff, p >> 24 & 0xff,
		  p >> 16 & 0xff, p >> 8 & 0xff, p & 0xff, i + 100);
      if (i == 1)
	return load ();
    }
  return 0;
}

/* A pointer can hold just a part of the address, too.  */
__attribute__((noipa)) int
shifted (int idx)
{
#pragma GCC unroll 2
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      void *p = &v.a[idx];
      do
	{
	  save_next ((uintptr_t) p & 0xff, i + 100);
	  p = (void *) ((uintptr_t) p >> 8);
	}
      while (steps);
      if (i == 1)
	return load ();
    }
  return 0;
}

/* The address of an element in a global array can have a part of V's address in
   its low bits.  */
char block[256] __attribute__((aligned (256)));

__attribute__((noipa)) int
in_block (int idx)
{
#pragma GCC unroll 2
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      uintptr_t p = (uintptr_t) &v.a[idx];
      do
	{
	  save_next ((uintptr_t) &block[p & 0xff] & 0xff, i + 100);
	  p >>= 8;
	}
      while (steps);
      if (i == 1)
	return load ();
    }
  return 0;
}

/* The same with a local array.  START is 0.  */
__attribute__((noipa)) int
in_local_block (int idx, int start)
{
#pragma GCC unroll 2
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      char buf[256] __attribute__((aligned (256)));
      char *b = &buf[start];
      uintptr_t p = (uintptr_t) &v.a[idx];
      do
	{
	  save_next ((uintptr_t) &b[p & 0xff] & 0xff, i + 100);
	  p >>= 8;
	}
      while (steps);
      if (i == 1)
	return load ();
    }
  return 0;
}

/* Each invocation has a V of its own, so tail recursion can't reuse it.  */
__attribute__((noipa)) int
recurse (int idx, int depth, int *prev)
{
  for (int i = 0; i < 2; i++)
    {
      struct s v;
      save (&v.a[idx], depth * 10 + i);
      if (i == 1)
	{
	  if (depth == 0)
	    return *prev;
	  return recurse (idx, depth - 1, &v.a[idx]);
	}
    }
  return 0;
}

int
main (void)
{
  struct dev d = { 0, 0 };

  if (twice (3) != 101)
    __builtin_abort ();
  if (twice_call (3) != 101)
    __builtin_abort ();
  if (many (3, 0) != 100 || many (3, 1) != 101 || many (2, 4) != 104)
    __builtin_abort ();
  if (two_elements (3) != 103)
    __builtin_abort ();
  if (in_memory (&d, 2) != 8)
    __builtin_abort ();
  if (integer () != 6)
    __builtin_abort ();
  if (distance (3) != 101)
    __builtin_abort ();
  if (distance_to_base () != 101 || distance_to_param ((uintptr_t) base) != 101)
    __builtin_abort ();
  if (distance_to_low_byte () != 101 || distance_to_half () != 101)
    __builtin_abort ();
  if (halves (3) != 101 || swapped () != 101 || bytes () != 101)
    __builtin_abort ();
  if (shifted (3) != 101 || in_block (3) != 101
      || in_local_block (3, 0) != 101)
    __builtin_abort ();
  if (recurse (3, 1, 0) != 11)
    __builtin_abort ();
  return 0;
}
