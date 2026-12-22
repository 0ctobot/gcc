/* A load doesn't get what was stored to the same address in another address
   space, since that's different memory.  */
/* { dg-do compile { target { ! ia32 } } } */
/* { dg-options "-O2 -favoid-store-forwarding" } */

int
store_gs (unsigned long p, short x)
{
  *(short __seg_gs *) (p + 2) = x;
  return *(int *) p;
}

int
load_gs (unsigned long p, short x)
{
  *(short *) (p + 2) = x;
  return *(int __seg_gs *) p;
}

/* { dg-final { scan-assembler-times {\tmovl\t\(%[re]di\), %eax\n\tret} 1 } } */
/* { dg-final { scan-assembler-times {\tmovl\t%gs:\(%[re]di\), %eax\n\tret} 1 } } */
