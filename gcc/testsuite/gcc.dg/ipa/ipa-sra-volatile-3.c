/* { dg-do compile } */
/* { dg-options "-O2 -fdump-ipa-sra-details -fdump-tree-optimized" } */

/* The structures aren't volatile, but some accesses to their members are.
   Those have to stay in the callee when a structure is passed by value, so
   IPA-SRA must not replace that parameter with its members.  */

struct S { int x; int y; int z[6]; };

#define V(e) (*(volatile __typeof__ (e) *) &(e))

static __attribute__ ((noinline)) int
load_twice (struct S s)
{
  int a = V (s.x);
  int b = V (s.x);
  return a + b;
}

static __attribute__ ((noinline)) int
load_unused (struct S s, int k)
{
  V (s.y);
  return k;
}

static __attribute__ ((noinline)) int
store (struct S s, struct S t)
{
  V (s.x) = 5;
  return s.y + t.y;
}

int
f1 (struct S *p)
{
  return load_twice (*p);
}

int
f2 (struct S *p, int k)
{
  return load_unused (*p, k);
}

int
f3 (struct S *p, struct S *q)
{
  return store (*p, *q);
}

/* { dg-final { scan-ipa-dump-not "Will split parameter 0" "sra" } } */
/* { dg-final { scan-ipa-dump-times "Will split parameter 1" 1 "sra" } } */
/* { dg-final { scan-tree-dump-times { ={v} MEM} 3 "optimized" } } */
/* { dg-final { scan-tree-dump-times { ={v} 5;} 1 "optimized" } } */
