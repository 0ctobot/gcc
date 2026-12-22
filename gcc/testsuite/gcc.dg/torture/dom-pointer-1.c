/* { dg-do run } */

/* P and Q are equal if the array that Q points to follows the one that P points
   to in memory.  GCC knows which array P belongs to, so a store through P can't
   change the other one.  P must not replace Q.  */

#define NI __attribute__ ((noipa))

int a[4], b[4];
int *end;

NI int *
get (int *p)
{
  return p;
}

/* GCC takes a value from several lines of assembly for an expensive one.  */

static inline int *
hide (int *p)
{
  int *q;
  asm ("\n\n\n" : "=r" (q) : "0" (p));
  return q;
}

NI int
b_after_a (long n)
{
  int *q = get (b);
  int *p = a + n;
  end = p;
  if (p != q)
    return 7;
  b[0] = 1;
  *q = 7;
  return b[0];
}

NI int
a_after_b (long n)
{
  int *q = get (a);
  int *p = b + n;
  end = p;
  if (p != q)
    return 7;
  a[0] = 1;
  *q = 7;
  return a[0];
}

NI int
hidden_b_after_a (long n)
{
  int *q = hide (b);
  int *p = a + n;
  end = p;
  if (p != q)
    return 7;
  b[0] = 1;
  *q = 7;
  return b[0];
}

NI int
hidden_a_after_b (long n)
{
  int *q = hide (a);
  int *p = b + n;
  end = p;
  if (p != q)
    return 7;
  a[0] = 1;
  *q = 7;
  return a[0];
}

int
main (void)
{
  if (b_after_a (4) != 7
      || a_after_b (4) != 7
      || hidden_b_after_a (4) != 7
      || hidden_a_after_b (4) != 7)
    __builtin_abort ();
  return 0;
}
