/* PR target/54412 */
/* { dg-do run } */
/* { dg-require-effective-target alloca } */
/* { dg-additional-options "-std=gnu17 -Wno-psabi" } */

/* A parameter of a function without a prototype arrives in its promoted type,
   and the callee converts it to the declared one.  The local copy needs the
   alignment of the declared type, whether the parameter arrived in a register
   or on the stack.  Each call runs at every 16-byte multiple of the alignment
   boundary, so a slot aligned only to the frame's alignment can't pass by
   luck.  */

typedef char achar __attribute__ ((aligned (64)));
typedef unsigned short ashort __attribute__ ((aligned (64)));
typedef float afloat __attribute__ ((aligned (64)));
typedef int aint __attribute__ ((aligned (64)));
typedef double adouble __attribute__ ((aligned (64)));

int fails;

__attribute__ ((noipa)) void
check (const void *p)
{
  if ((__UINTPTR_TYPE__) p & 63)
    fails++;
}

__attribute__ ((noipa)) int
in_regs (c, s, f, i, d)
     achar c;
     ashort s;
     afloat f;
     aint i;
     adouble d;
{
  check (&c);
  check (&s);
  check (&f);
  check (&i);
  check (&d);
  return c + s + f + i + d;
}

__attribute__ ((noipa)) int
on_stack (i1, i2, i3, i4, i5, i6, i7, i8, d1, d2, d3, d4, d5, d6, d7, d8,
	  c, s, f, i, d)
     long i1, i2, i3, i4, i5, i6, i7, i8;
     double d1, d2, d3, d4, d5, d6, d7, d8;
     achar c;
     ashort s;
     afloat f;
     aint i;
     adouble d;
{
  check (&c);
  check (&s);
  check (&f);
  check (&i);
  check (&d);
  return (i1 + i2 + i3 + i4 + i5 + i6 + i7 + i8
	  + d1 + d2 + d3 + d4 + d5 + d6 + d7 + d8 + c + s + f + i + d);
}

int
main (void)
{
  for (int i = 1; i <= 8; i++)
    {
      char *volatile p = __builtin_alloca (16 * i);
      achar c = i;
      ashort s = 1000;
      afloat f = 20;
      aint n = 300;
      adouble d = 4000;
      p[0] = 0;
      if (in_regs (c, s, f, n, d) != 5320 + i)
	__builtin_abort ();
      if (on_stack (1L, 1L, 1L, 1L, 1L, 1L, 1L, 1L,
		    1., 1., 1., 1., 1., 1., 1., 1., c, s, f, n, d) != 5336 + i)
	__builtin_abort ();
    }
  if (fails)
    __builtin_abort ();
  return 0;
}
