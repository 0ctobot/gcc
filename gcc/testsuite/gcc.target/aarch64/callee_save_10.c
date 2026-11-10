/* { dg-do compile { target lp64 } } */
/* { dg-options "-O2 -mtune=neoverse-n1" } */

/* Two of the three cases keep three values live across a call.  A
   callee-saved register that one of these cases already uses can cost the
   same in the other one as a caller save of x2.  That tie has to be broken
   like the tie between x2 and a register that nothing uses yet, in favor of
   the callee-saved register.  Otherwise the values get more registers and
   stack slots than they need.  */

void use (long *, long, long, long);
long get (long);
extern long t[];

void
f (long *p, int c)
{
  switch (c)
    {
    case 0:
      {
	long x = get (2);
	long y = t[3];
	long z = t[2];
	use (t, z, x, y);
	use (t, x, y, z);
	t[1] = x;
	break;
      }
    case 1:
      break;
    case 2:
      {
	long x = get (5);
	long y = t[1];
	long z = p[2];
	use (t, y, x, z);
	use (t, x, y, z);
	break;
      }
    }
  t[0]++;
}

/* { dg-final { scan-assembler {\tstp\tx29, x30, \[sp, -48\]!} } } */
/* { dg-final { scan-assembler-not {\t(ld|st)r\tx[0-9]+, \[sp} } } */
