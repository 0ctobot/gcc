/* { dg-do compile } */
/* { dg-require-visibility "" } */
/* { dg-options "-O2 -mwaitpkg -mmwait -mmwaitx" } */

/* A store that another thread makes before the monitor is armed doesn't end the
   wait.  As such, each loop has to read its variable again between the two
   instructions, or else it can wait for a store that has already been made.  */

#define TEST(monitor, wait, monitor_args, wait_args)			\
  extern int var_##wait __attribute__ ((visibility ("hidden")));	\
									\
  void									\
  wait_##wait (void)							\
  {									\
    while (!var_##wait)							\
      {									\
	__builtin_ia32_##monitor monitor_args;				\
	if (!var_##wait)						\
	  __builtin_ia32_##wait wait_args;				\
      }									\
  }

TEST (umonitor, umwait, (&var_umwait), (0, 1000))
TEST (monitor, mwait, (&var_mwait, 0, 0), (0, 0))
TEST (monitorx, mwaitx, (&var_mwaitx, 0, 0), (0, 0, 0))

/* { dg-final { scan-assembler-times {\mumonitor\M(?:(?!\tumwait\M).)*?\tmovl\tvar_umwait\M} 1 } } */
/* { dg-final { scan-assembler-times {\mmonitor\M(?:(?!\tmwait\M).)*?\tmovl\tvar_mwait\M} 1 } } */
/* { dg-final { scan-assembler-times {\mmonitorx\M(?:(?!\tmwaitx\M).)*?\tmovl\tvar_mwaitx\M} 1 } } */
