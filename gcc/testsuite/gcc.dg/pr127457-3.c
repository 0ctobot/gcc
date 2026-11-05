/* PR middle-end/127457 */
/* { dg-do run } */
/* { dg-options "-O2" } */

/* A const pointer to a string has one value, no matter if the function that
   reads it optimizes for size.  A string that is less aligned than the -O2
   function would align it must not get a second copy.  The string is long
   enough for x86 to raise its alignment as well.  */

static const char *const text = "a string long enough to be word-aligned";

__attribute__((noipa, no_reorder, optimize ("Os"))) const char *
os_text (void)
{
  return text;
}

__attribute__((noipa, no_reorder)) const char *
o2_text (void)
{
  return text;
}

int
main (void)
{
  if (os_text () != o2_text ())
    __builtin_abort ();
  return 0;
}
