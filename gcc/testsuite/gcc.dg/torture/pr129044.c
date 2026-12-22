/* PR tree-optimization/129044 */
/* { dg-do run } */

/* A single bit of a value that is shifted by one in each iteration is only
   set in one iteration.  A loop doesn't end there if that iteration skips the
   test of the bit.  */

#define NOIPA __attribute__ ((noipa))

volatile int sink;

NOIPA int
right (unsigned char x)
{
  x |= 0x80;
  for (int i = 0; i < 10; i++)
    {
      if (i != 7 && (x & 1))
	return i;
      x >>= 1;
    }
  return -1;
}

NOIPA int
right_after_shift (unsigned char x)
{
  x |= 0x80;
  for (int i = 0; i < 10; i++)
    {
      x >>= 1;
      if (i != 6 && (x & 1))
	return i;
    }
  return -1;
}

NOIPA int
left (void)
{
  unsigned int x = 1;
  for (int i = 0; i < 12; i++)
    {
      if (i != 9 && (x & 0x200))
	return i;
      x <<= 1;
    }
  return -1;
}

NOIPA int
left_after_shift (void)
{
  unsigned long long x = 1;
  for (int i = 0; i < 9; i++)
    {
      x <<= 1;
      if (i != 5 && (x & 0x40))
	return i;
    }
  return -1;
}

NOIPA int
sign_bit (void)
{
  unsigned char x = 1;
  for (int i = 0; i < 10; i++)
    {
      if (i != 7)
	{
	  sink = i;
	  if ((signed char) x < 0)
	    return i;
	}
      x <<= 1;
    }
  return -1;
}

NOIPA int
variable_skip (int skip)
{
  unsigned int x = 1;
  int i;
  for (i = 0; i < 12; i++)
    {
      if (i != skip)
	{
	  sink = i;
	  if (x & 0x200)
	    break;
	}
      x <<= 1;
    }
  return i;
}

/* The value stays zero, so that a later iteration leaves the loop.  */

NOIPA int
zero (unsigned char x)
{
  x |= 1;
  for (int i = 0; i < 12; i++)
    {
      if (i != 8 && x == 0)
	return i;
      x <<= 1;
    }
  return -1;
}

int
main (void)
{
  if (right (0) != -1 || right (4) != 2)
    __builtin_abort ();
  if (right_after_shift (0) != -1 || right_after_shift (4) != 1)
    __builtin_abort ();
  if (left () != -1)
    __builtin_abort ();
  if (left_after_shift () != -1)
    __builtin_abort ();
  if (sign_bit () != -1)
    __builtin_abort ();
  if (variable_skip (9) != 12 || variable_skip (8) != 9)
    __builtin_abort ();
  if (zero (0) != 9)
    __builtin_abort ();
  return 0;
}
