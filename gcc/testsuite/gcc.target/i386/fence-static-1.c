/* { dg-do compile } */
/* { dg-options "-O2 -msse2 -fdump-tree-optimized" } */

/* Another thread can access the static variables on the other side of a memory
   barrier.  As such, a call to a function that contains one has to count as
   reading and writing them, even though the function doesn't name them.  */

#define TEST(name)							\
  static int var_##name;						\
									\
  __attribute__ ((noinline)) static void				\
  barrier_##name (void)							\
  {									\
    __builtin_ia32_##name ();						\
  }									\
									\
  int									\
  load_twice_##name (void)						\
  {									\
    int first = var_##name;						\
    barrier_##name ();							\
    return first - var_##name;						\
  }									\
									\
  void									\
  store_twice_##name (void)						\
  {									\
    var_##name = 1;							\
    barrier_##name ();							\
    var_##name = 7;							\
  }

TEST (mfence)
TEST (lfence)
TEST (sfence)
TEST (pause)

/* { dg-final { scan-tree-dump-times "= var_mfence;" 2 "optimized" } } */
/* { dg-final { scan-tree-dump-times "= var_lfence;" 2 "optimized" } } */
/* { dg-final { scan-tree-dump-times "= var_sfence;" 2 "optimized" } } */
/* { dg-final { scan-tree-dump-times "= var_pause;" 2 "optimized" } } */
/* { dg-final { scan-tree-dump "var_mfence = 1;" "optimized" } } */
/* { dg-final { scan-tree-dump "var_lfence = 1;" "optimized" } } */
/* { dg-final { scan-tree-dump "var_sfence = 1;" "optimized" } } */
/* { dg-final { scan-tree-dump "var_pause = 1;" "optimized" } } */
