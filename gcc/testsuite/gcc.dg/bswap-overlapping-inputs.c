/* { dg-do run } */
/* { dg-options "-O2" } */

static unsigned __attribute__ ((noipa))
assemble (const unsigned char *p)
{
  unsigned b = p[1], a = p[0];
  return ((b << 8) + a) | b;
}

static unsigned __attribute__ ((noipa))
assemble_reverse (const unsigned char *p)
{
  unsigned a = p[0], b = p[1];
  return ((a << 8) + b) | a;
}

int
main (void)
{
  /* The inner sum reads both bytes.  The outer OR must also put
     bits from the second byte into the low byte.  */
  const unsigned char p[2] = { 0x10, 0x81 };
  if (assemble (p) != 0x8191U)
    __builtin_abort ();
  /* Also exercise the overlap when the first byte has the higher weight.  */
  if (assemble_reverse (p) != 0x1091U)
    __builtin_abort ();
  return 0;
}
