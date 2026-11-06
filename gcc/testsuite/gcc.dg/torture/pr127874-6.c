/* PR tree-optimization/127874 */
/* { dg-do run } */
/* { dg-additional-options "-funsafe-math-optimizations" } */

/* Same as pr127874-4.c, but the result of the call is used in an expression
   that gets simplified together with the call.  A noreturn attribute would be
   ignored on some of these builtins, _Noreturn isn't.  */

#include <setjmp.h>

#define STR1(x) #x
#define STR(x) STR1 (x)
#define ASMNAME(name) __asm__ (STR (__USER_LABEL_PREFIX__) name)

typedef __SIZE_TYPE__ size_t;

_Noreturn size_t strlen (const char *) ASMNAME ("my_strlen");
_Noreturn int ffs (int) ASMNAME ("my_ffs");
_Noreturn double sqrt (double) ASMNAME ("my_sqrt");
_Noreturn double ceil (double) ASMNAME ("my_ceil");
extern void abort (void);

static jmp_buf env;

__attribute__((used)) size_t
my_strlen (const char *p)
{
  longjmp (env, 1);
}

__attribute__((used)) int
my_ffs (int i)
{
  longjmp (env, 1);
}

__attribute__((used)) double
my_sqrt (double x)
{
  longjmp (env, 1);
}

__attribute__((used)) double
my_ceil (double x)
{
  longjmp (env, 1);
}

/* Folded to *p == 0.  */

__attribute__((noipa)) int
t1 (const char *p)
{
  return strlen (p) == 0;
}

/* Folded to i == 0.  */

__attribute__((noipa)) int
t2 (int i)
{
  return ffs (i) == 0;
}

/* Folded to 0.  */

__attribute__((noipa)) int
t3 (int i)
{
  return ffs (i) > 40;
}

/* Folded to a single call to sqrt that does return.  */

__attribute__((noipa)) double
t4 (double x)
{
  return sqrt (x) * sqrt (x);
}

/* Converted to sqrtf (x).  */

__attribute__((noipa)) float
t5 (float x)
{
  return sqrt (x);
}

/* Converted to a call to __builtin_iceil that does return.  */

__attribute__((noipa)) int
t6 (double x)
{
  return ceil (x);
}

#define RUN(call)		\
  do				\
    {				\
      if (!setjmp (env))	\
	{			\
	  call;			\
	  abort ();		\
	}			\
    }				\
  while (0)

int
main (void)
{
  RUN (t1 ("abc"));
  RUN (t2 (4));
  RUN (t3 (4));
  RUN (t4 (4.0));
  RUN (t5 (4.0f));
  RUN (t6 (4.0));
  return 0;
}
