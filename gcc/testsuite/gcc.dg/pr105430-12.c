/* PR c/105430 */
/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-gimple -fdump-tree-optimized" } */

/* A volatile member of a const object can change after the object is
   initialized.  An automatic object that's initialized with such a member and
   overrides a part of it has to read the rest from the member instead of
   taking it from the const object's initializer.  Only an object with static
   storage duration uses the initializer.  */

union u
{
  int a;
  struct { int b, c; } r;
};
struct from
{
  int k;
  volatile union u u;
  volatile union u arr[2];
  volatile struct { union u u; } s;
};
struct to
{
  union u u;
  int k;
};
struct outer
{
  struct from f;
  int k;
};

static const struct from from
  = { 1, { .r = { 1, 2 } }, { { .r = { 3, 4 } }, { .r = { 5, 6 } } },
      { { .r = { 7, 8 } } } };

void use (struct to *);
void use_outer (struct outer *);

void
member (void)
{
  struct to d = { .u = from.u, .u.r.b = 9 };
  use (&d);
}

void
element (void)
{
  struct to d = { .u = from.arr[1], .u.r.b = 9 };
  use (&d);
}

void
nested (void)
{
  struct to d = { .u = from.s.u, .u.r.b = 9 };
  use (&d);
}

/* The same goes for a volatile part of an object that's copied as a whole.  */

void
copied_member (void)
{
  struct outer d = { .f = from, .f.u.r.b = 9 };
  use_outer (&d);
}

void
copied_element (void)
{
  struct outer d = { .f = from, .f.arr[1].r.b = 9 };
  use_outer (&d);
}

void
copied_nested (void)
{
  struct outer d = { .f = from, .f.s.u.r.b = 9 };
  use_outer (&d);
}

void
whole (void)
{
  struct to d = { .u = from.u };
  use (&d);
}

void
fixed (void)
{
  static struct to d = { .u = from.u, .u.r.b = 9 };
  use (&d);
}

/* { dg-final { scan-tree-dump-times " ={v} from" 14 "optimized" } } */
/* { dg-final { scan-tree-dump " ={v} from\\.u\\.r\\.c;" "optimized" } } */
/* { dg-final { scan-tree-dump " ={v} from\\.arr\\\[1\\\]\\.r\\.c;" "optimized" } } */
/* { dg-final { scan-tree-dump " ={v} from\\.s\\.u\\.r\\.c;" "optimized" } } */
/* { dg-final { scan-tree-dump "static struct to d = {\\.u={\\.r={\\.b=9, \\.c=2}}}" "gimple" } } */
