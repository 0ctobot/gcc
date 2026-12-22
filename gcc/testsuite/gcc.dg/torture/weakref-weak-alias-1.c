/* { dg-do run } */
/* { dg-require-weak-override "" } */
/* { dg-require-alias "" } */
/* { dg-additional-sources "weakref-weak-alias-1a.c" } */

/* A weakref stands for the symbol that it names, so a weakref to a weak alias
   runs whichever definition of that weak alias the linker picks.  The function
   that the weak alias names in this unit says nothing about the call.  */

extern int calls;

static int
local_value (int x)
{
  return x * 2;
}

int weak_value (int) __attribute__ ((weak, alias ("local_value")));
static int value_ref (int) __attribute__ ((weakref ("weak_value")));

/* A weakref to a weakref goes on to the symbol that the second one names.  */
static int value_ref2 (int) __attribute__ ((weakref ("value_ref")));

static void
local_empty (void)
{
}

void weak_empty (void) __attribute__ ((weak, alias ("local_empty")));
static void empty_ref (void) __attribute__ ((weakref ("weak_empty")));

/* The empty body must not make this function const.  */
static __attribute__ ((noinline)) void
const_caller (void)
{
  empty_ref ();
}

static int local_var = 1;
extern int weak_var __attribute__ ((weak, alias ("local_var")));
static int var_ref __attribute__ ((weakref ("weak_var")));

int
main (void)
{
  if (value_ref (3) != 7 || value_ref2 (4) != 8)
    __builtin_abort ();
  const_caller ();
  if (calls != 1)
    __builtin_abort ();
  if (var_ref != 5)
    __builtin_abort ();
  return 0;
}
