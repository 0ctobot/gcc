/* PR tree-optimization/119720 */
/* A declared object can end in the middle of an element of its trailing array
   when the array is declared as [], [0] or [1].  Reading the first field of
   such an element doesn't imply that the second one exists.  */
/* { dg-do run { target { { *-*-linux* *-*-gnu* *-*-uclinux* } && mmap } } } */
/* { dg-require-alias "" } */
/* { dg-options "-O2 -fno-strict-aliasing -fhoist-adjacent-loads --param l1-cache-line-size=64" } */

#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>

#define SIZE 4096

struct pair { int a; int b; };

/* The last 4 bytes of each union are the first field of an element.  */
union packet
{
  char raw[SIZE];
  struct { char hdr[SIZE - 4]; struct pair items[]; } flex;
  struct { char hdr[SIZE - 4]; struct pair items[0]; } zero;
  struct { char hdr[SIZE - 12]; struct pair items[1]; } one;
};

union packet buf[2] __attribute__ ((aligned (SIZE)));

/* The first page of buf as an object of its own, which nothing is known to
   follow.  */
extern union packet pkt __attribute__ ((alias ("buf")));

__attribute__ ((noipa)) int
flex_const (int c)
{
  return c ? pkt.flex.items[0].a : pkt.flex.items[0].b;
}

__attribute__ ((noipa)) int
flex_var (int c, int i)
{
  return c ? pkt.flex.items[i].a : pkt.flex.items[i].b;
}

__attribute__ ((noipa)) int
zero_const (int c)
{
  return c ? pkt.zero.items[0].a : pkt.zero.items[0].b;
}

__attribute__ ((noipa)) int
zero_var (int c, int i)
{
  return c ? pkt.zero.items[i].a : pkt.zero.items[i].b;
}

__attribute__ ((noipa)) int
one_var (int c, int i)
{
  return c ? pkt.one.items[i].a : pkt.one.items[i].b;
}

int
main ()
{
  int val = 42;

  if (sysconf (_SC_PAGESIZE) != SIZE)
    return 0;
  __builtin_memcpy (&buf[0].raw[SIZE - 4], &val, 4);
  if (mprotect (&buf[1], SIZE, PROT_NONE))
    return 0;

  if (flex_const (1) != 42
      || flex_var (1, 0) != 42
      || zero_const (1) != 42
      || zero_var (1, 0) != 42
      || one_var (1, 1) != 42)
    abort ();

  if (mprotect (&buf[1], SIZE, PROT_READ | PROT_WRITE))
    abort ();
  return 0;
}
