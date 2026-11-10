/* { dg-do run } */
/* { dg-additional-options "-ftrivial-auto-var-init=zero -Wno-uninitialized -Wno-maybe-uninitialized" } */

/* A goto or a case label that skips the declaration of a variable can't bring
   a value of the variable to its declaration, unless control also comes back
   from there to a place above the declaration without leaving the block.  An
   initializer that reads the variable has to find zeroes otherwise.  See
   auto-init-self-5.c for jumps that do bring a value along.  */

struct S { int a, b[6]; };

__attribute__ ((noipa)) void
dirty_stack (void)
{
  volatile unsigned char buf[1024];
  for (int i = 0; i < 1024; i++)
    buf[i] = 0x5b;
}

__attribute__ ((noipa)) int
forward_goto (int err, int c)
{
  int ret = -1;
  if (err)
    goto out;
  int x = x;
  if (c)
    x = 1;
  ret = x;
out:
  return ret;
}

__attribute__ ((noipa)) int
case_label (int k, int c)
{
  int ret;
  switch (k)
    {
    case 0:;
      int x = x;
      if (c)
	x = 1;
      ret = x;
      break;
    default:
      ret = 9;
    }
  return ret;
}

__attribute__ ((noipa)) int
aggregate (int err, int i)
{
  int ret = -1;
  if (err)
    goto out;
  struct S s = s;
  s.b[i]++;
  ret = s.a * 100 + s.b[0] * 10 + s.b[5];
out:
  return ret;
}

/* The jump back leaves the block of x, which ends the lifetime of x.  */

__attribute__ ((noipa)) int
outer_loop (int n)
{
  int ret = 0;
again:
  {
    if (n == 2)
      goto skip;
    int x = x;
    x += n;
    ret = ret * 10 + x;
  skip:;
  }
  if (--n)
    goto again;
  return ret;
}

int
main (void)
{
  dirty_stack ();
  if (forward_goto (0, 0) != 0)
    __builtin_abort ();
  dirty_stack ();
  if (forward_goto (0, 1) != 1 || forward_goto (1, 0) != -1)
    __builtin_abort ();
  dirty_stack ();
  if (case_label (0, 0) != 0)
    __builtin_abort ();
  dirty_stack ();
  if (case_label (0, 1) != 1 || case_label (1, 0) != 9)
    __builtin_abort ();
  dirty_stack ();
  if (aggregate (0, 5) != 1)
    __builtin_abort ();
  dirty_stack ();
  if (aggregate (0, 0) != 10 || aggregate (1, 0) != -1)
    __builtin_abort ();
  dirty_stack ();
  if (outer_loop (4) != 431)
    __builtin_abort ();
  return 0;
}
