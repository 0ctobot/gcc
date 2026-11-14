/* A weak function with SIMD clones and an alias.  The clones are named after
   the function, so its definition has to keep its name.  */
/* { dg-do compile } */
/* { dg-require-effective-target lto } */
/* { dg-require-effective-target vect_simd_clones } */
/* { dg-require-weak "" } */
/* { dg-require-alias "" } */
/* { dg-options "-O2 -fopenmp-simd -flto -ffat-lto-objects" } */

#pragma omp declare simd notinbranch
__attribute__ ((weak, const)) int
f (int x)
{
  return x * x + 1;
}

int f_alias (int) __attribute__ ((alias ("f")));

/* { dg-final { scan-assembler {_ZGV\w+_f:} } } */
