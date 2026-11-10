/* { dg-do run } */

/* Like stack-var-field-addr-8.c, but the pure accessors may also read memory
   through the pointer that they return.  They would do so behind the end of the
   variable or with a type that the variable doesn't have.  The end of its scope
   can't change what they read there, so FRE still uses the result of the first
   iteration's call in the second iteration.  */

struct S { long pad; int f; int g; };
struct big { struct S s; long more[8]; long off; };
struct other { short off; short pad[7]; };

/* The offset of the field is only in the bigger structure that starts with
   *P.  */
__attribute__((noinline)) int *
field_big (struct S *p, int big)
{
  if (big)
    return (int *) ((char *) p + ((struct big *) p)->off);
  return &p->f;
}

/* The offset is in a structure of another type.  */
__attribute__((noinline)) int *
field_other (void *p, int other)
{
  if (other)
    return (int *) ((char *) p + ((struct other *) p)->off);
  return &((struct S *) p)->f;
}

__attribute__((noipa)) int
two_vars (int sel, int big)
{
  struct S y;

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	*field_big (sel ? &v : &w, big) = i + 100;
      }
      if (i == 0)
	*field_big (&y, big) = 42;
    }
  return y.f;
}

__attribute__((noipa)) int
one_var (int big)
{
  struct S y;

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v;
	int *p = field_big (&v, big);
	if (i == 0)
	  asm volatile ("" : : "r" (p));
	else
	  *p = 101;
      }
      if (i == 0)
	y.f = 42;
    }
  asm volatile ("" : "+m" (y));
  return y.f;
}

__attribute__((noipa)) int
other_type (int sel, int other)
{
  struct S y;

  for (int i = 0; i < 2; i++)
    {
      {
	struct S v, w;
	*field_other (sel ? &v : &w, other) = i + 100;
      }
      if (i == 0)
	*field_other (&y, other) = 42;
    }
  return y.f;
}

int
main (void)
{
  struct big b = { { 0, 1, 2 }, { 0 }, __builtin_offsetof (struct S, g) };
  struct other o = { __builtin_offsetof (struct S, g) };

  if (*field_big (&b.s, 1) != 2
      || field_other (&o, 1) != (int *) ((char *) &o + o.off))
    __builtin_abort ();

  if (two_vars (0, 0) != 42 || two_vars (1, 0) != 42
      || one_var (0) != 42
      || other_type (0, 0) != 42 || other_type (1, 0) != 42)
    __builtin_abort ();
  return 0;
}
