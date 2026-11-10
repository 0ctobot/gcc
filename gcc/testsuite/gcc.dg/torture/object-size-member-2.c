/* { dg-do run } */

/* A function that only reads memory is called for two members of a union.  They
   start at the same address and have different sizes.  The second call must not
   be replaced by the first one, since the function returns the size.  */

union u { char a[4]; char b[16]; };
union u g;

/* Return the size of the object at P, or 0 if some of its first N bytes have
   certain values.  This is too large to be inlined early.  */

static __SIZE_TYPE__
room (const char *p, int n)
{
  int locked = 0;
  for (int i = 0; i < n; i++)
    {
      locked |= p[i] == 1 && p[i + 1] == 2;
      locked |= p[i] == 4 && p[i + 2] == 3;
    }
  return locked ? 0 : __builtin_dynamic_object_size (p, 1);
}

__attribute__((noipa)) int
fits (__SIZE_TYPE__ n1, __SIZE_TYPE__ n2)
{
  return n1 <= room (g.a, 2) && n2 <= room (g.b, 2);
}

int
main (void)
{
  if (!fits (sizeof (g.a), sizeof (g.b)))
    __builtin_abort ();
  return 0;
}
