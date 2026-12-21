/* PR tree-optimization/129159 */
/* { dg-do run } */

/* The counter wraps in the last iteration, which leaves the loop before the
   array is accessed.  Its final value has to be the wrapped one in a wider
   type, too.  */

#define NOIPA __attribute__ ((noipa))

unsigned short a[48];
unsigned int b[256];

NOIPA unsigned long long
down (unsigned int n)
{
  unsigned int i = 38;
  while (i < n)
    {
      a[(unsigned long long) i + 2] = a[(unsigned long long) i + 1] + a[i];
      i--;
    }
  return i;
}

NOIPA unsigned long long
down_by_three (unsigned int n)
{
  unsigned int i = 39;
  while (i < n)
    {
      a[(unsigned long long) i + 2] += a[i];
      i -= 3;
    }
  return (unsigned long long) i + 1;
}

NOIPA unsigned long long
down_two_exits (unsigned int n, unsigned int m)
{
  unsigned int i = 38;
  while (i < n)
    {
      if (a[i] == m)
	break;
      a[(unsigned long long) i + 1] = 1;
      i--;
    }
  return i;
}

NOIPA unsigned long long
down_short (unsigned short n)
{
  unsigned short i = 38;
  while (i < n)
    {
      a[(unsigned long long) i + 2] = a[(unsigned long long) i + 1] + a[i];
      i--;
    }
  return i;
}

NOIPA unsigned long long
up_char (unsigned char n)
{
  unsigned char i = 200;
  while (i >= n)
    {
      b[(unsigned long long) i] = b[(unsigned long long) i - 1] + 1;
      i++;
    }
  return i;
}

NOIPA unsigned int
final_value_as_index (unsigned int n, unsigned int *p)
{
  unsigned int i = 38;
  while (i < n)
    {
      a[(unsigned long long) i + 2] = a[(unsigned long long) i + 1] + a[i];
      i--;
    }
  return p[(unsigned long long) i - 0xfffffffe];
}

NOIPA unsigned long long
no_access (unsigned int n)
{
  unsigned int i = 38;
  while (i < n)
    {
      __asm__ volatile ("");
      i--;
    }
  return i;
}

int
main (void)
{
  if (down (103) != 0xffffffff)
    __builtin_abort ();
  if (down_by_three (103) != 0xfffffffeULL)
    __builtin_abort ();
  if (down_two_exits (103, 0xffffffff) != 0xffffffff)
    __builtin_abort ();
  if (down_short (103) != 0xffff)
    __builtin_abort ();
  if (up_char (100) != 0)
    __builtin_abort ();
  b[0] = 1, b[1] = 2, b[2] = 3;
  if (final_value_as_index (103, b) != 2)
    __builtin_abort ();
  if (no_access (103) != 0xffffffff)
    __builtin_abort ();
  return 0;
}
