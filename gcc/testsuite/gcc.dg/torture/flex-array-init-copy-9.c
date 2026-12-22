/* Copy const objects as flex-array-init-copy-8.c does, but the string is in a
   struct that has nothing except the flexible array member and hence no
   size.  */
/* { dg-do run } */
/* { dg-require-effective-target int32 } */
/* { dg-additional-options "-std=gnu23" } */

#define ONLY_FLEX
#include "flex-array-init-copy-8.c"
