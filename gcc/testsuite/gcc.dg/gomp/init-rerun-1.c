/* { dg-do compile } */
/* { dg-options "-O2 -fopenmp -fdump-tree-gimple" } */

/* A jump back makes these initializers run again.  An atomic read or capture
   through a pointer can see the value of the previous run, so the initializer
   gets built in a temporary.  */

struct S { int a, b; };

extern void use (int *);

void
atomic_read (int n, int *p)
{
again:;
  struct S x = { .a = 7 + n, .b = ({ int v;
				     #pragma omp atomic read
				     v = *p;
				     v; }) };
  p = &x.a;
  use (p);
  if (n--)
    goto again;
}

void
atomic_capture (int n, int *p)
{
again:;
  struct S y = { .a = 7 + n, .b = ({ int v;
				     #pragma omp atomic capture
				     { v = *p; *p = 5; }
				     v; }) };
  p = &y.a;
  use (p);
  if (n--)
    goto again;
}

/* { dg-final { scan-tree-dump-not {[xy]\.[ab] = } "gimple" } } */
/* { dg-final { scan-tree-dump-times {[xy] = D\.[0-9]+;} 2 "gimple" } } */
