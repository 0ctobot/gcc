/* A warning in a function that's inlined from a system header is hidden if all
   of the calls that lead to it are in system headers too, but not if one of
   them is in user code, even through a macro from a system header.  */
/* { dg-do compile } */
/* { dg-options "-O2 -Wall -Wno-system-headers" } */

#include "Wsystem-headers-inline-1.h"

void
user_call (void)
{
  char b[4];
  clear (b, 31);
  sink (b);
}

void
user_macro (void)
{
  char b[4];
  CLEAR (b, 32);
  sink (b);
}

void
user_nested (void)
{
  char b[4];
  clear_by_macro (b, 33);
  sink (b);
}

/* All of the warnings are at the memset in the header.  */
/* { dg-warning "offset \\\[4, 30\\\] is out of the bounds" "" { target *-*-* } 8 } */
/* { dg-warning "offset \\\[4, 31\\\] is out of the bounds" "" { target *-*-* } 8 } */
/* { dg-warning "offset \\\[4, 32\\\] is out of the bounds" "" { target *-*-* } 8 } */
