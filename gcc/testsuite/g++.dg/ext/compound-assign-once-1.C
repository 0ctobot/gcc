// { dg-do run }
// { dg-options "" }

// A compound assignment to a complex part of a packed member evaluates the
// side effects in its left operand just once, and the operand stays an lvalue.

extern "C" void abort ();

struct __attribute__ ((packed)) P { char x; _Complex int c; } p, q[4];

int n;

int
inc ()
{
  return ++n;
}

template <typename T>
void
f (T &t)
{
  __real__ (n++, t.c) += 1;
}

void
check (int real, int imag, int count)
{
  if (__real__ p.c != real || __imag__ p.c != imag || n != count)
    abort ();
  p.c = 0;
  n = 0;
}

int
main ()
{
  __real__ (n = 1, p.c) += 1;
  check (1, 0, 1);

  __imag__ (inc (), p.c) += 5;
  check (0, 5, 1);

  __real__ (n++, inc (), p.c) -= 3;
  check (-3, 0, 2);

  ++__imag__ (inc (), p.c);
  check (0, 1, 1);

  f (p);
  check (1, 0, 1);

  __real__ q[inc ()].c += 2;
  if (__real__ q[1].c != 2)
    abort ();
  check (0, 0, 1);
}
