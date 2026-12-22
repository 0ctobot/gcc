// { dg-do run }

// A value above the check turns out to be equal to the checked value, but the
// check isn't reached from there since a call in between throws an exception.

#define N __attribute__((noipa))

// This is W, which the first passes don't see.
#define SAME(W, A, B) \
  ({ unsigned t_ = (A) + (W); t_ += (B); t_ -= (A); t_ -= (B); t_; })

int seen;
int zero;

N __attribute__((pure)) int
pure_throw (int x)
{
  if (!zero)
    throw 1;
  return x;
}

N __attribute__((const)) int
const_throw (int x)
{
  if (x)
    throw 1;
  return x;
}

N void
use (unsigned, int)
{
  __builtin_abort ();
}

N void
f1 (unsigned w, unsigned a, unsigned b)
{
  unsigned v = w * 3;

  seen = SAME (w, a, b) * 3 > 7;
  int t = pure_throw (a);
  if (v > 7)
    __builtin_unreachable ();
  use (v, t);
}

N void
f2 (unsigned w, unsigned a, unsigned b)
{
  unsigned v = w * 3;

  seen = SAME (w, a, b) * 3 > 7;
  int t = const_throw (a);
  if (v > 7)
    __builtin_unreachable ();
  use (v, t);
}

int
main ()
{
  for (int i = 0; i < 2; i++)
    {
      seen = 0;
      try
	{
	  if (i)
	    f1 (100, 5, 7);
	  else
	    f2 (100, 5, 7);
	}
      catch (int)
	{
	  if (!seen)
	    __builtin_abort ();
	}
    }
  return 0;
}
