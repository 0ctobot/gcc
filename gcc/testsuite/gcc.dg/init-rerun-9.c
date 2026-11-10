/* { dg-do compile { target musttail } } */
/* { dg-options "-O0 -ftrivial-auto-var-init=zero" } */

/* No code may follow a musttail call, such as a store in the cleanup of a block
   that remembers whether an initializer in the block has run already.  Only a
   block that a jump from outside can enter needs that store.  */

struct S { int a, b; };

extern int g (int);
extern int use (struct S *);

int
scalar (int n)
{
again:;
  int x = n > 3 ? x : 0;
  if (n++ < 9)
    goto again;
  __attribute__ ((musttail)) return g (x);
}

int
aggregate (int n)
{
again:;
  struct S s = { .a = g (n) };
  if (use (&s))
    goto again;
  __attribute__ ((musttail)) return g (n);
}

int
aggregate_self (int n)
{
again:;
  struct S s = { .a = n > 3 ? s.b : 0, .b = n };
  if (use (&s))
    goto again;
  __attribute__ ((musttail)) return g (n);
}
