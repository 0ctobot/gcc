/* PR tree-optimization/129821 */
/* { dg-do run } */

struct { int g[8]; int h[8]; } s;

__attribute__((noipa)) unsigned
f (int n)
{
  unsigned acc = 0;
  for (unsigned char w = 0; w != (unsigned char) n; w++)
    {
      int i = w;
      s.g[i % 8] = 1;
      while (i < 5)
	{
	  if (s.g[i])
	    break;
	  if (s.g[i - 1] != 2)
	    break;
	  i++;
	}
      acc += i;
    }
  return acc;
}

int
main (void)
{
  f (16);
  if (s.h[0] != 0)
    __builtin_abort ();
  return 0;
}
