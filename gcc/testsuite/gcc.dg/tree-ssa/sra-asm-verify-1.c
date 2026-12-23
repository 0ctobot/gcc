/* { dg-do compile } */
/* { dg-options "-O2 -fchecking=1 -fdump-tree-esra-details" } */

/* The asm writes U through a cast of its address, which doesn't force U to
   live in memory.  Verifying the SSA operands of the asm used to mark U as
   addressable again, so SRA only replaced U with checking disabled.  */

void *
f (void **p)
{
  union { void *val; char c[1]; } u;

  asm volatile ("" : "=r" (*(__UINTPTR_TYPE__ *) u.c) : "m" (*p) : "memory");
  return u.val;
}

/* { dg-final { scan-tree-dump "Created a replacement for u" "esra" } } */
