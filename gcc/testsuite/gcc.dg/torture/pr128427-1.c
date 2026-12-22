/* PR rtl-optimization/128427 */
/* { dg-do run } */
/* { dg-require-effective-target int32plus } */

/* A division that both arms of a branch start with can trap, so it must
   not be moved above a call that might not return.  */

extern void exit (int);
extern void abort (void);

volatile int sink, leave, take;

__attribute__((noipa)) void
maybe_exit (void)
{
  if (leave)
    exit (0);
}

__attribute__((noipa)) void
g (void)
{
  sink++;
}

__attribute__((noipa)) int
f (int y, int c)
{
  int r;
  if (c)
    goto other;
  maybe_exit ();
  if (take)
    {
      r = 100 / y;
      g ();
      sink += r;
      return r - 1;
    }
other:
  r = 100 / y;
  g ();
  return r * 3;
}

int
main ()
{
  if (f (2, 1) != 150 || f (2, 0) != 150)
    abort ();
  take = 1;
  if (f (2, 0) != 49)
    abort ();
  leave = 1;
  f (0, 0);
  abort ();
}
