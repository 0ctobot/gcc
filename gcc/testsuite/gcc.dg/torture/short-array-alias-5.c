/* A constant index outside of an array's bounds reaches what's next to the
   array.  A store to the struct that the array is in doesn't overwrite that,
   and an initializer of the array doesn't tell what it contains.  */
/* { dg-do run } */
/* { dg-options "-std=gnu11 -fno-strict-aliasing" } */

struct hdr { int n; int data[1]; };
struct msg { struct hdr h; int storage[4]; } M;
struct arr { int x[4]; };
struct two { struct arr a; struct arr b; } T;

static const struct hdr ch = { 1, { 2 } };
static const struct arr ca = { { 1, 2, 3, 4 } };
static const struct { int a[2]; int b[2]; } table[3]
  = { { { 1, 2 }, { 3, 4 } },
      { { 5, 6 }, { 7, 8 } },
      { { 9, 10 }, { 11, 12 } } };

__attribute__((noipa)) void
store_header (struct msg *p)
{
  p->h.data[2] = 7;
  p->h = ch;
}

__attribute__((noipa)) void
clear_header (struct msg *p)
{
  p->h.data[3] = 7;
  p->h = (struct hdr) {};
}

__attribute__((noipa)) void
past_end (struct two *p)
{
  p->a.x[5] = 7;
  p->a = ca;
}

__attribute__((noipa)) void
before_start (struct two *p)
{
  p->b.x[-2] = 7;
  p->b = ca;
}

__attribute__((noipa)) int
load_past_end (int i)
{
  return table[i].a[2];
}

__attribute__((noipa)) int
load_before_start (int i)
{
  return table[i].b[-1];
}

int
main (void)
{
  store_header (&M);
  if (M.storage[1] != 7)
    __builtin_abort ();
  clear_header (&M);
  if (M.storage[2] != 7)
    __builtin_abort ();
  past_end (&T);
  if (T.b.x[1] != 7)
    __builtin_abort ();
  T.a.x[2] = 0;
  before_start (&T);
  if (T.a.x[2] != 7)
    __builtin_abort ();
  if (load_past_end (1) != 7 || load_before_start (1) != 6)
    __builtin_abort ();
  return 0;
}
