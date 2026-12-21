/* PR rtl-optimization/128136 */
/* { dg-do compile { target { ! ia32 } } } */
/* { dg-options "-O2" } */

/* The same address in different address spaces is different memory, so none of
   these loads can use the value that was stored.  */

int
f1 (long p)
{
  *(int __seg_gs *) p = 1;
  return *(int *) p;
}

int
f2 (long p)
{
  *(int __seg_fs *) p = 2;
  return *(int __seg_gs *) p;
}

/* This one can.  */

int
f3 (long p)
{
  *(int __seg_fs *) p = 3;
  return *(int __seg_fs *) p;
}

/* { dg-final { scan-assembler-times "movl\[ \t\]+\\(%\[re\]di\\), %eax" 1 } } */
/* { dg-final { scan-assembler-times "movl\[ \t\]+%gs:\\(%\[re\]di\\), %eax" 1 } } */
/* { dg-final { scan-assembler-times "movl\[ \t\]+\\\$3, %eax" 1 } } */
