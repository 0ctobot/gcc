/* { dg-do run } */
/* { dg-require-effective-target indirect_jumps } */
/* { dg-require-effective-target label_values } */

/* The unreachable check is in a loop that consists of computed gotos, and it's
   only reached if the program jumps to it.  */

__attribute__((noipa)) int
interpret (unsigned v, const unsigned char *p)
{
  static void *const ops[] = { &&check, &&end, &&next };
  int r = 1;

next:
  goto *ops[*p++];
check:
  if (v > 1)
    __builtin_unreachable ();
  r = v;
  goto next;
end:
  return r;
}

int
main (void)
{
  static const unsigned char end[] = { 2, 1 }, check[] = { 0, 1 };

  if (interpret (6, end) != 1 || interpret (0, check) != 0)
    __builtin_abort ();
  return 0;
}
