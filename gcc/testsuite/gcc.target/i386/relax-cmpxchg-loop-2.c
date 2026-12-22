/* { dg-do run { target ia32 } } */
/* { dg-options "-O2 -march=i586 -mno-mmx -mno-sse -mno-80387 -mrelax-cmpxchg-loop -Wno-sync-nand" } */
/* { dg-timeout 10 } */

/* Without SSE and the x87 there's no atomic load of 8 bytes on ia32.  */

#define T unsigned long long
#include "relax-cmpxchg-loop-1.c"
