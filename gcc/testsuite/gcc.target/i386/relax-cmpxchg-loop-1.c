/* { dg-do run { target int128 } } */
/* { dg-options "-O2 -mcx16 -mrelax-cmpxchg-loop -Wno-sync-nand" } */
/* { dg-timeout 10 } */

/* There may be no atomic load for a double word.  -mrelax-cmpxchg-loop must
   not compare the expected value with a value that was never loaded then.  */

#ifndef T
#define T unsigned __int128
#define SKIP !__builtin_cpu_supports ("cmpxchg16b")
#endif

#define HALF (sizeof (T) * 4)
#define VAL(HI, LO) (((T) (HI) << HALF) | (T) (LO))

T mem;

#define CHECK(EXPR, RESULT, NEWVAL)			\
  do							\
    {							\
      mem = VAL (5, 6);					\
      if ((EXPR) != (RESULT) || mem != (NEWVAL))	\
	__builtin_abort ();				\
    }							\
  while (0)

__attribute__ ((noipa)) void
test (T a, T b)
{
  /* These don't loop, so check them first.  */
  CHECK (__sync_bool_compare_and_swap (&mem, a, b), 1, b);
  CHECK (__sync_val_compare_and_swap (&mem, a, b), a, b);
  CHECK (__sync_val_compare_and_swap (&mem, a + 1, b), a, a);
  CHECK (__sync_val_compare_and_swap (&mem, a + VAL (1, 0), b), a, a);

  CHECK (__sync_lock_test_and_set (&mem, b), a, b);
  CHECK (__sync_fetch_and_add (&mem, b), a, a + b);
  CHECK (__sync_fetch_and_sub (&mem, b), a, a - b);
  CHECK (__sync_fetch_and_and (&mem, b), a, a & b);
  CHECK (__sync_fetch_and_or (&mem, b), a, a | b);
  CHECK (__sync_fetch_and_xor (&mem, b), a, a ^ b);
  CHECK (__sync_fetch_and_nand (&mem, b), a, ~(a & b));
  CHECK (__sync_add_and_fetch (&mem, b), a + b, a + b);
  CHECK (__sync_sub_and_fetch (&mem, b), a - b, a - b);
  CHECK (__sync_and_and_fetch (&mem, b), a & b, a & b);
  CHECK (__sync_or_and_fetch (&mem, b), a | b, a | b);
  CHECK (__sync_xor_and_fetch (&mem, b), a ^ b, a ^ b);
  CHECK (__sync_nand_and_fetch (&mem, b), ~(a & b), ~(a & b));
}

int
main (void)
{
#ifdef SKIP
  if (SKIP)
    return 0;
#endif
  test (VAL (5, 6), VAL (3, 12));
  return 0;
}
