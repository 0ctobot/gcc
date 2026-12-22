/* { dg-do compile } */
/* { dg-options "-O2 -msse2 -mclflushopt -mclwb" } */

/* These builtins write a cache line back to memory with everything that was
   stored to it before, and another thread or a device can change the memory
   afterwards.  As such, neither the store in front of them nor the load behind
   them can go away.  */

#define TEST(name)							\
  void									\
  store_twice_##name (int *p)						\
  {									\
    *p = 1;								\
    __builtin_ia32_##name (p);						\
    *p = 2;								\
  }									\
									\
  int									\
  load_twice_##name (int *p)						\
  {									\
    int first = *p;							\
    __builtin_ia32_##name (p);						\
    return first - *p;							\
  }

TEST (clflush)
TEST (clflushopt)
TEST (clwb)

/* { dg-final { scan-assembler-times {\tmovl\t\$1, \(%[re][a-z]+\)} 3 } } */
/* { dg-final { scan-assembler-times {\tmovl\t\$2, \(%[re][a-z]+\)} 3 } } */
/* { dg-final { scan-assembler-times {\tsubl\t\(%[re][a-z]+\), %e[a-z]+} 3 } } */
