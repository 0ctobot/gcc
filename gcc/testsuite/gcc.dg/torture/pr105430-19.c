/* PR c/105430 */
/* { dg-do run } */

/* A range designator's list whose side effects must not run twice is saved and
   only tells which parts are initialized.  Even if just an empty member has an
   initializer with side effects, and all other parts are overridden, the list
   still has to be evaluated once.  */

struct empty { };
struct zero { int z[0]; };
struct s { int a; struct empty e; int b; };
struct t { int a; struct zero z; int b; };
struct nested { struct s s; int c; };
union u { struct s s; int c; };

int n = 3, calls;

__attribute__((noipa)) struct empty
make_empty (void)
{
  calls++;
  return (struct empty) { };
}

__attribute__((noipa)) struct zero
make_zero (void)
{
  calls++;
  return (struct zero) { };
}

__attribute__((noipa)) int
value (void)
{
  calls++;
  return n;
}

#define CHECK(count, cond)		\
  do					\
    {					\
      if (calls != (count) || !(cond))	\
	__builtin_abort ();		\
      calls = 0;			\
    }					\
  while (0)

int
main (void)
{
  {
    struct s x[2] = { [0 ... 1] = { .a = n, .e = make_empty (), .b = 1 },
		      [0 ... 1].a = 5, [0 ... 1].b = 6 };
    CHECK (1, x[0].a == 5 && x[1].a == 5 && x[0].b == 6 && x[1].b == 6);
  }
  {
    struct s x[3] = { [0 ... 2] = { .a = n, .e = make_empty (), .b = 1 },
		      [0].a = 5, [0].b = 6, [1].a = 7, [1].b = 8,
		      [2].a = 9, [2].b = 10 };
    CHECK (1, x[0].a == 5 && x[1].a == 7 && x[2].a == 9 && x[2].b == 10);
  }
  {
    struct t x[2] = { [0 ... 1] = { .a = n, .z = make_zero (), .b = 1 },
		      [0 ... 1].a = 5, [0 ... 1].b = 6 };
    CHECK (1, x[0].a == 5 && x[1].b == 6);
  }
  {
    struct nested x[2]
      = { [0 ... 1] = { .s = { .a = n, .e = make_empty (), .b = 1 }, .c = 4 },
	  [0 ... 1].s.a = 5, [0 ... 1].s.b = 6, [0 ... 1].c = 7 };
    CHECK (1, x[0].s.a == 5 && x[1].s.b == 6 && x[1].c == 7);
  }
  {
    union u x[2]
      = { [0 ... 1] = { .s = { .a = n, .e = make_empty (), .b = 1 } },
	  [0 ... 1].s.a = 5, [0 ... 1].s.b = 6 };
    CHECK (1, x[0].s.a == 5 && x[1].s.b == 6);
  }

  /* The same when some of the other parts stay.  */
  {
    struct s x[2] = { [0 ... 1] = { .a = n, .e = make_empty (), .b = 1 },
		      [1].a = 5 };
    CHECK (1, x[0].a == 3 && x[1].a == 5 && x[0].b == 1 && x[1].b == 1);
  }
  {
    struct s x[2] = { [0 ... 1] = { .a = value (), .e = { }, .b = 1 },
		      [0 ... 1].b = 6 };
    CHECK (1, x[0].a == 3 && x[1].a == 3 && x[0].b == 6 && x[1].b == 6);
  }
  return 0;
}
