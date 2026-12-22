/* { dg-do run { target int32 } } */
/* { dg-additional-options "-ftrapv" } */
/* { dg-require-effective-target trapping } */
/* { dg-require-fork "" } */

#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

/* The product overflows, which has to trap.  Dropping the two negations and
   multiplying in the unsigned type of the second one would hide it.  */

int __attribute__ ((noipa))
mul (int a, unsigned int b)
{
  return -a * (int) -b;
}

int
main (void)
{
  pid_t child = fork ();
  int status = 0;
  if (child == 0)
    {
      volatile int x = mul (-3, 0xc0000000);
      exit (0);
    }
  else if (child == -1)
    return 0;
  if (wait (&status) == child && status == 0)
    abort ();
  return 0;
}
