/* { dg-do run } */
/* { dg-options "-O2" } */

/* The initializer of S0 is a copy of C0's.  It has no data for the flexible
   array member.  */

struct S { char a; short b; int c; short s[]; };

static const struct S c0 = { 1, 2, 3 };
static const struct S s0 = c0;

__attribute__((noipa)) unsigned long
fixed_offset (void)
{
  return __builtin_object_size (&s0, 0);
}

__attribute__((noipa)) unsigned long
variable_offset (int i)
{
  return __builtin_dynamic_object_size ((const char *) &s0 + i, 0);
}

int
main (void)
{
  if (fixed_offset () != sizeof (struct S)
      || variable_offset (2) != sizeof (struct S) - 2)
    __builtin_abort ();
  return 0;
}
