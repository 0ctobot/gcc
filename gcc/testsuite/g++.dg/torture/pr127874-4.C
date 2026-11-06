// PR tree-optimization/127874
// { dg-do run }

// A comparison of a noreturn strlen call with zero mustn't be folded to a test
// of the first character.

#define STR1(x) #x
#define STR(x) STR1 (x)

extern "C" __SIZE_TYPE__ strlen (const char *)
  __asm__ (STR (__USER_LABEL_PREFIX__) "my_strlen") __attribute__ ((noreturn));

extern "C" __attribute__ ((used)) __SIZE_TYPE__
my_strlen (const char *)
{
  __builtin_exit (0);
}

__attribute__ ((noipa)) bool
f (const char *p)
{
  return strlen (p) == 0;
}

int
main ()
{
  f ("abc");
  __builtin_abort ();
}
