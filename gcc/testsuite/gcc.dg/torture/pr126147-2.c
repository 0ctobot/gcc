/* { dg-do run } */
/* { dg-additional-options "-fipa-pta -fallow-store-data-races" } */

/* When store data races are allowed, if-conversion turns the conditional store
   to p[i].x into a load and an unconditional store after IPA-PTA has run.  The
   late modref summary of set then says that the call kills all of S, while the
   IPA-PTA use set still says that the call doesn't read S.  The caller's stores
   to S are needed anyway.  */

struct pair { int x, y; };

int cond[4] = { 1, 0, 1, 0 };

__attribute__ ((noinline, noclone)) static void
set (struct pair *p, const int *c)
{
  for (int i = 0; i < 4; i++)
    {
      p[i].y = 0;
      if (c[i])
	p[i].x = 1;
    }
}

__attribute__ ((noinline, noclone)) static int
test (void)
{
  struct pair s[4];
  s[0].x = 11;
  s[1].x = 12;
  s[2].x = 13;
  s[3].x = 14;
  set (s, cond);
  return s[0].x * 1000 + s[1].x * 100 + s[2].x * 10 + s[3].x;
}

int
main (void)
{
  if (test () != 1 * 1000 + 12 * 100 + 1 * 10 + 14)
    __builtin_abort ();
  return 0;
}
