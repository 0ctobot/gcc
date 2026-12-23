/* { dg-do run } */
/* { dg-additional-options "-ftrivial-auto-var-init=pattern" } */

/* V is as good as undefined if it only holds the pattern.  */

#include "reassoc-undef-1.c"
