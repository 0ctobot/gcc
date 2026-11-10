/* { dg-do compile } */
/* { dg-options "-O2 -ftrivial-auto-var-init=zero -fdump-tree-gimple" } */

/* These initializers run again, but their first run cannot read the variable.
   An initializer that doesn't take the address of its variable can only find
   it through a pointer once the declaration has been reached before, and that
   always holds for a compound literal.  The variable then has no use for the
   automatic initialization ahead of its initializer, even where the
   initializer gets built in a temporary for the sake of a later run.  */

struct S { int k; char buf[1020]; };

extern int g (int);
extern int use (const struct S *);

int
by_call (int n)
{
retry:;
  struct S s = { .k = g (n) };
  if (use (&s))
    goto retry;
  return s.k;
}

int
scalar (int n)
{
retry:;
  int x = g (n);
  if (g (x))
    goto retry;
  return x;
}

void
literal (int n)
{
  const struct S *p = 0;
  for (int i = 0; i < n; i++, p = &(struct S) { .k = g (p ? p->k : i) })
    use (p);
}

/* { dg-final { scan-tree-dump-not {\.DEFERRED_INIT} "gimple" } } */
