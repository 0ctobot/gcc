/* PR c/105430 */
/* { dg-do run } */

/* A compound literal whose address isn't taken can't change after it's
   initialized, even if a part of it is volatile.  When a literal with a
   volatile union initializes an automatic object, a designator for another
   member of the union replaces the member that the literal initialized, the
   same as in a static object.  */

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
};
struct to
{
  struct from f;
  int k;
};

#define LITERAL (struct from) { 1, { .a = 5 }, { { .a = 6 }, { .a = 7 } } }

static struct to s1 = { .f = LITERAL, .f.u.r.c = 9 };
static struct to s2 = { .f = LITERAL, .f.arr[1].r.c = 9 };

__attribute__((noipa)) void
check (struct to *d, struct to *s)
{
  if (d->f.k != 1
      || d->f.u.r.b != s->f.u.r.b
      || d->f.arr[0].a != 6
      || d->f.arr[1].r.b != s->f.arr[1].r.b)
    __builtin_abort ();
}

int
main (void)
{
  struct to d1 = { .f = LITERAL, .f.u.r.c = 9 };
  struct to d2 = { .f = LITERAL, .f.arr[1].r.c = 9 };
  check (&d1, &s1);
  check (&d2, &s2);
  if (d1.f.u.r.c != 9 || d2.f.arr[1].r.c != 9)
    __builtin_abort ();
  return 0;
}
