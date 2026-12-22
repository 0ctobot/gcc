/* { dg-do run } */
/* { dg-additional-options "-ftree-loop-if-convert -fno-tree-vectorize" } */

/* The converted loop is the only copy of the loop with these options, and its
   scalar statements aren't replaced by vector ones.  */

#include "ifcvt-undef-4.c"
