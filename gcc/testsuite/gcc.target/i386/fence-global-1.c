/* { dg-do compile } */
/* { dg-require-visibility "" } */
/* { dg-options "-O2 -mwaitpkg -mmwait -mmwaitx -mserialize -mrtm -mtsxldtrk" } */
/* { dg-additional-options "-mwbnoinvd -mpku" } */

/* Another thread can change a global variable while one of these builtins runs,
   and wrpkru can take away the access to it.  As such, the second load of the
   variable has to stay.  */

#define TEST(name, ...)							\
  extern int var_##name __attribute__ ((visibility ("hidden")));	\
									\
  int									\
  load_twice_##name (void)						\
  {									\
    int first = var_##name;						\
    __builtin_ia32_##name (__VA_ARGS__);				\
    return first - var_##name;						\
  }

TEST (tpause, 0, 1000)
TEST (umwait, 0, 1000)
TEST (mwait, 0, 0)
TEST (mwaitx, 0, 0, 0)
TEST (serialize)
TEST (wbinvd)
TEST (xbegin)
TEST (xend)
TEST (xsusldtrk)
TEST (xresldtrk)
TEST (wbnoinvd)
TEST (wrpkru, 0)

/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_tpause\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_umwait\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_mwait\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_mwaitx\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_serialize\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_wbinvd\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_xbegin\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_xend\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_xsusldtrk\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_xresldtrk\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_wbnoinvd\M} 2 } } */
/* { dg-final { scan-assembler-times {\t(?:mov|sub)l\tvar_wrpkru\M} 2 } } */
