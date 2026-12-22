/* { dg-do compile { target { ! ia32 } } } */
/* { dg-require-visibility "" } */
/* { dg-options "-O2 -muintr -mfsgsbase -musermsr" } */

/* A user interrupt handler can run once clui has returned or stui has started
   and another thread can run its handler once it gets the interrupt that
   senduipi sends.  As such, the accesses on both sides have to stay.  */

extern int var_clui __attribute__ ((visibility ("hidden")));
extern int var_stui __attribute__ ((visibility ("hidden")));
extern int var_senduipi __attribute__ ((visibility ("hidden")));

int
load_twice_clui (void)
{
  int first = var_clui;
  __builtin_ia32_clui ();
  return first - var_clui;
}

int
load_twice_stui (void)
{
  int first = var_stui;
  __builtin_ia32_stui ();
  return first - var_stui;
}

void
store_twice_senduipi (unsigned long long index)
{
  var_senduipi = 1;
  __builtin_ia32_senduipi (index);
  var_senduipi = 7;
}

/* The flags can block interrupts, a segment base determines which memory an
   address refers to, and an MSR can have any effect.  As such, the second load
   has to stay after a write to any of these as well.  */

#define TEST(name, space, ...)						\
  extern space int var_##name __attribute__ ((visibility ("hidden")));	\
									\
  int									\
  load_twice_##name (void)						\
  {									\
    int first = var_##name;						\
    __builtin_ia32_##name (__VA_ARGS__);				\
    return first - var_##name;						\
  }

TEST (writeeflags_u64, , 0)
TEST (wrfsbase32, __seg_fs, 0)
TEST (wrfsbase64, __seg_fs, 0)
TEST (wrgsbase32, __seg_gs, 0)
TEST (wrgsbase64, __seg_gs, 0)
TEST (uwrmsr, , 0, 0)

/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_clui\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_stui\M} 2 } } */
/* { dg-final { scan-assembler-times {\tmovl\t\$[17], var_senduipi\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_writeeflags_u64\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\t%fs:var_wrfsbase32\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\t%fs:var_wrfsbase64\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\t%gs:var_wrgsbase32\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\t%gs:var_wrgsbase64\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_uwrmsr\M} 2 } } */
