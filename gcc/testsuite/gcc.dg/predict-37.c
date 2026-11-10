/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-profile_estimate-details" } */

/* A __builtin_expect () hint on a && b says how often both are true.  The
   probability of b by itself follows from that and from how often a is true.
   The same goes for any other branch that only runs on some of the paths to a
   PHI node of constants.  */

#define likely(x) __builtin_expect (!!(x), 1)
#define unlikely(x) __builtin_expect (!!(x), 0)
#define half(x) __builtin_expect_with_probability (!!(x), 1, 0.5)

void slow (void);
void fast (void);
int ext (int);

/* The second call returns nonzero in 20% of the cases, which makes 10% for the
   pair.  */

void
and (int a, int b)
{
  int v = half (ext (a)) && ext (b);
  if (unlikely (v))
    slow ();
  fast ();
}

/* Likewise for a zero from both calls.  */

void
or (int a, int b)
{
  int v = half (ext (a)) || ext (b);
  if (likely (v))
    fast ();
  else
    slow ();
}

/* The same through an inlined body, whose branches already have guessed
   probabilities.  */

static inline __attribute__ ((always_inline)) int
both (int a, int b)
{
  return half (ext (a)) && ext (b);
}

void
inlined (int a, int b)
{
  if (unlikely (both (a, b)))
    slow ();
  fast ();
}

/* An error code that only one of the paths can set.  */

void
error_code (int a, int b)
{
  int err = 0;
  if (half (ext (a)))
    {
      if (ext (b))
	err = -22;
    }
  if (unlikely (err))
    slow ();
  fast ();
}

/* The same if the error code can also come from another call.  */

int
retry (int a, int b)
{
  int err = ext (a);
  if (half (err))
    {
      if (b)
	err = ext (b);
      else
	err = -5;
    }
  if (unlikely (err))
    return err;
  return 0;
}

/* The third call runs in 25% of the cases, so 40% are enough.  */

void
and3 (int a, int b, int c)
{
  int v = half (ext (a)) && half (ext (b)) && ext (c);
  if (unlikely (v))
    slow ();
  fast ();
}

/* Two paths lead to the third call, which runs in 75% of the cases.  */

void
two_paths (int a, int b, int c)
{
  int v = 0;
  if (half (ext (a)) || half (ext (b)))
    {
      if (ext (c))
	v = 1;
    }
  if (unlikely (v))
    slow ();
  fast ();
}

/* The first call is rarely nonzero, which explains the hint already.  */

void
rare_first (int a, int b)
{
  int v = unlikely (ext (a)) && ext (b);
  if (unlikely (v))
    slow ();
  fast ();
}

/* EVRP turns !v into v ^ 1.  */

void
negated (int a, int b)
{
  int v = half (ext (a)) && ext (b);
  if (likely (!v))
    fast ();
  else
    slow ();
}

/* The first pair is true in 10% of the cases, so the last call runs in 45% of
   them and gets 22.2%.  */

void
two_pairs (int a, int b, int c, int d)
{
  int v = (half (ext (a)) && ext (b)) || (half (ext (c)) && ext (d));
  if (unlikely (v))
    slow ();
  fast ();
}

/* 25% of the cases never get to the hint.  The third call runs in two thirds of
   the others, so 15% are enough.  */

int
early_return (int a, int b, int c)
{
  int v = 0;
  if (half (ext (a)))
    {
      if (half (ext (b)))
	return 1;
    }
  else if (ext (c))
    v = 1;
  if (unlikely (v))
    slow ();
  fast ();
  return 0;
}

/* There are too many paths to the hint to follow them all.  That doesn't
   matter, since none of them leaves before the hint.  */

void
many_paths (int a, int b, int c, int d, int e, int f)
{
  int err = 0;
  if (half (ext (a)))
    {
      if (ext (b))
	err = -22;
      else
	{
	  if (c)
	    fast ();
	  if (d)
	    fast ();
	  if (e)
	    fast ();
	  if (f)
	    fast ();
	}
    }
  if (unlikely (err))
    slow ();
  fast ();
}

/* The second call has a hint of its own.  */

void
own_hint (int a, int b)
{
  int v = half (ext (a)) && likely (ext (b));
  if (unlikely (v))
    slow ();
  fast ();
}

/* { dg-final { scan-tree-dump-times "Lowered guessed probability of edge \[0-9\]+->\[0-9\]+ to __builtin_expect hint: 20.0%" 8 "profile_estimate" } } */
/* { dg-final { scan-tree-dump-times "Lowered guessed probability of edge \[0-9\]+->\[0-9\]+ to __builtin_expect hint: 22.2%" 1 "profile_estimate" } } */
/* { dg-final { scan-tree-dump-times "Lowered guessed probability of edge \[0-9\]+->\[0-9\]+ to __builtin_expect hint: 40.0%" 1 "profile_estimate" } } */
/* { dg-final { scan-tree-dump-times "Lowered guessed probability of edge \[0-9\]+->\[0-9\]+ to __builtin_expect hint: 15.0%" 1 "profile_estimate" } } */
/* { dg-final { scan-tree-dump-times "Lowered guessed probability of edge \[0-9\]+->\[0-9\]+ to __builtin_expect hint: 13.3%" 1 "profile_estimate" } } */
/* { dg-final { scan-tree-dump-times "Lowered guessed probability" 12 "profile_estimate" } } */
