/* { dg-do run } */
/* { dg-additional-options "-ftree-loop-if-convert" } */

/* With this option, the converted loop can be the only copy of the loop.  */

#include "ifcvt-undef-2.c"
