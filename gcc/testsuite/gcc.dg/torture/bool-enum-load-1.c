/* A load of an enum that's based on _Bool relies on the byte being 0 or 1.  The
   byte can have any other value where the source doesn't load it, so GCC has to
   mask the value when it makes the load unconditional.  */
/* { dg-do run } */
/* { dg-options "-std=gnu23" } */

enum E : _Bool { E0, E1 };
union U { enum E e; unsigned char c; } u;
int out[16];

__attribute__((noipa)) void
load_if_set (int is_enum, int n)
{
  for (int i = 0; i < n; i++)
    out[i] = is_enum ? u.e : 1;
}

__attribute__((noipa)) void
load_if_clear (int is_char, int n)
{
  for (int i = 0; i < n; i++)
    out[i] = is_char ? 1 : u.e;
}

/* The masked value must not end up in memory if the loop doesn't store
   anything.  */
__attribute__((noipa)) int
store_if_set (const int *set, int n)
{
  union U v[2];
  v[0].c = v[1].c = 0x5a;
  for (int i = 0; i < n; i++)
    if (set[i])
      v[1].e = E1;
  return v[n & 1].c;
}

__attribute__((noipa)) void
check (void)
{
  for (int i = 0; i < 16; i++)
    {
      if (out[i] != 1)
	__builtin_abort ();
      out[i] = 0;
    }
}

int
main (void)
{
  static int set[17];

  u.c = 0x5a;
  load_if_set (0, 16);
  check ();
  load_if_clear (1, 16);
  check ();
  u.e = E1;
  load_if_set (1, 16);
  check ();
  load_if_clear (0, 16);
  check ();

  if (store_if_set (set, 17) != 0x5a)
    __builtin_abort ();
  set[8] = 1;
  if (store_if_set (set, 17) != 1)
    __builtin_abort ();
  return 0;
}
