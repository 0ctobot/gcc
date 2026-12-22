/* { dg-do run { target avx2_runtime } } */
/* { dg-additional-options "-mavx2" } */

/* More of the loops are vectorized with AVX2.  */

#include "ifcvt-undef-4.c"
