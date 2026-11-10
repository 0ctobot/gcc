/* A constant index past the end of an array that's inside the elements of an
   outer array reaches the storage behind the outer array from the last
   element, so a variable index into the outer array doesn't bound the
   access.  */
/* { dg-do run } */
/* { dg-options "-std=gnu11 -fno-strict-aliasing" } */

struct hdr { int n; int data[1]; };
struct box { struct hdr h[2]; int storage[4]; } B;
struct mark { struct { int n; int d[0]; } h[2]; int storage[4]; } M;
struct rows { int before[2]; int m[2][4]; int after[4]; } R;

__attribute__((noipa)) int
one (struct box *p, int i)
{
  p->storage[0] = 1;
  p->h[i].data[1] = 2;
  return p->storage[0];
}

__attribute__((noipa)) int
zero (struct mark *p, int i)
{
  p->storage[0] = 1;
  p->h[i].d[0] = 2;
  return p->storage[0];
}

__attribute__((noipa)) int
past_row (struct rows *p, int i)
{
  p->after[0] = 1;
  p->m[i][4] = 2;
  return p->after[0];
}

__attribute__((noipa)) int
before_row (struct rows *p, int i)
{
  p->before[1] = 1;
  p->m[i][-1] = 2;
  return p->before[1];
}

/* The first store is needed by the load.  */
__attribute__((noipa)) void
dead_store (int i)
{
  B.storage[0] = 1;
  B.storage[1] = B.h[i].data[1];
  B.storage[0] = 3;
}

int
main (void)
{
  if (one (&B, 1) != 2 || zero (&M, 1) != 2
      || past_row (&R, 1) != 2 || before_row (&R, 0) != 2)
    __builtin_abort ();
  dead_store (1);
  if (B.storage[1] != 1)
    __builtin_abort ();
  return 0;
}
