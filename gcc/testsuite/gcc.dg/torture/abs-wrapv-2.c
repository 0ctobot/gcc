/* { dg-do run } */
/* { dg-additional-options "-fwrapv" } */

/* With -fwrapv, the absolute value of the lowest number is that number again,
   also for a bit-field that has fewer bits than the register it's in.  */

#define NI __attribute__ ((noipa))
#define ABS(X) ((X) < 0 ? -(X) : (X))
#define MIN (-1LL << 36)

struct S { long long pad : 5, f : 37; };

NI long long value (struct S *p) { return ABS (p->f); }
NI int lt_zero (struct S *p) { return ABS (p->f) < 0; }
NI int le_hundred (struct S *p) { return ABS (p->f) <= 100; }
NI int eq (struct S *p) { return ABS (p->f) == p->f; }
NI void store (struct S *p) { p->f = ABS (p->f); }

NI void
check (long long f, long long abs)
{
  struct S s = { -1, f };

  if (value (&s) != abs
      || lt_zero (&s) != (abs < 0)
      || le_hundred (&s) != (abs <= 100)
      || eq (&s) != (abs == f))
    __builtin_abort ();
  store (&s);
  if (s.f != abs || s.pad != -1)
    __builtin_abort ();
}

int
main (void)
{
  check (MIN, MIN);
  check (MIN + 1, -(MIN + 1));
  check (-MIN - 1, -MIN - 1);
  check (-101, 101);
  check (-100, 100);
  check (-1, 1);
  check (0, 0);
  check (100, 100);
  return 0;
}
