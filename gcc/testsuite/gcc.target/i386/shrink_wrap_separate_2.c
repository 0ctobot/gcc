/* { dg-do compile { target lp64 } } */
/* { dg-options "-O2" } */

/* No register can be shrink-wrapped separately in a function that realigns
   its stack.  A callee-saved register for one of the values that are live
   across the call to cold() would thus be saved on the hot path as well, so
   these values should be spilled on the cold path instead.  */

struct s { long a, b, c, d; };
void fill (void *, long);
long hot (void *);
__attribute__ ((cold)) long cold (long, long);
extern struct s g;

long
f (long a)
{
  char buf[64] __attribute__ ((aligned (32)));
  fill (buf, a);
  long r = hot (buf);
  if (r < 0)
    {
      long x = g.a, y = g.b, z = g.c, w = g.d;
      cold (x ^ z, y ^ w);
      g.a = w;
      g.b = x;
      g.c = y;
      g.d = z;
    }
  return r + 1;
}

/* { dg-final { scan-assembler-not {push[^\n]*%r(bx|1[2-5])} } } */
