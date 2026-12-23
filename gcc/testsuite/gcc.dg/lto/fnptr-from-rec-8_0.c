/* { dg-lto-do link } */
/* { dg-lto-options { { -O2 -flto -fdump-ipa-icf-optimized } } } */

/* The callbacks are identical, and identical code folding keeps the one that
   LTO sees first.  This has to be the callback of the first struct, no matter
   how the hash table that notes the stores orders them.  */

#define CALLBACK(N)						\
  struct s##N { int (*cb) (int); } v##N;			\
								\
  static int							\
  cb##N (int x)							\
  {								\
    return x * 3 + 1;						\
  }								\
								\
  void __attribute__ ((noinline))				\
  set##N (struct s##N *p)					\
  {								\
    p->cb = cb##N;						\
  }

#define FOR_EACH_CALLBACK(X)					\
  X (10) X (11) X (12) X (13) X (14) X (15) X (16) X (17)	\
  X (20) X (21) X (22) X (23) X (24) X (25) X (26) X (27)

#define SET(N) set##N (&v##N);

FOR_EACH_CALLBACK (CALLBACK)

int
main (void)
{
  FOR_EACH_CALLBACK (SET)
  return v10.cb (1) - v27.cb (1);
}

/* { dg-final { scan-wpa-ipa-dump-times "Semantic equality hit:cb10/\[0-9\]+->" 15 "icf" } } */
