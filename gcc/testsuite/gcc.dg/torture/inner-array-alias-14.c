/* A store to a whole header doesn't overwrite an element that lies behind the
   header, so it doesn't make an earlier store to that element dead, even
   though the element was stored through the header's own array.  */
/* { dg-do run } */
/* { dg-additional-options "-fno-strict-aliasing" } */

struct hdr1 { int n; int k; int d[1]; };
struct hdrf { int n; int k; int d[]; };
struct hdr0 { int n; int k; int d[0]; };
struct msg1 { struct hdr1 h; int storage[4]; };
struct msgf { struct hdrf h; int storage[4]; };
struct msg0 { struct hdr0 h; int storage[4]; };
struct many { struct hdr1 h[3]; int storage[4]; };

static const struct hdr1 c1 = { 1, 2, { 3 } };
static const struct hdrf cf = { 1, 2 };
static struct msgf var;

__attribute__((noipa)) void
one (struct msg1 *p, int i)
{
  p->h.d[i] = 7;
  p->h = c1;
}

__attribute__((noipa)) void
one_clear (struct msg1 *p, int i)
{
  p->h.d[i] = 7;
  p->h = (struct hdr1) {};
}

__attribute__((noipa)) void
flex (struct msgf *p, int i)
{
  p->h.d[i] = 7;
  p->h = cf;
}

__attribute__((noipa)) void
flex_clear (struct msgf *p, int i)
{
  p->h.d[i] = 7;
  p->h = (struct hdrf) {};
}

__attribute__((noipa)) void
zero_clear (struct msg0 *p, int i)
{
  p->h.d[i] = 7;
  p->h = (struct hdr0) {};
}

__attribute__((noipa)) void
element (struct many *p, int i, int j)
{
  p->h[j].d[i] = 7;
  p->h[j] = c1;
}

__attribute__((noipa)) void
variable (int i)
{
  var.h.d[i] = 7;
  var.h = (struct hdrf) {};
}

union buf
{
  int w[16];
  struct msg1 m1;
  struct msgf mf;
  struct msg0 m0;
  struct many many;
} u;

int
main (void)
{
#define CHECK(call, slot)	\
  do				\
    {				\
      u.w[slot] = 0;		\
      call;			\
      if (u.w[slot] != 7)	\
	__builtin_abort ();	\
    }				\
  while (0)
  CHECK (one (&u.m1, 2), 4);
  CHECK (one_clear (&u.m1, 2), 4);
  CHECK (flex (&u.mf, 2), 4);
  CHECK (flex_clear (&u.mf, 2), 4);
  CHECK (zero_clear (&u.m0, 2), 4);
  CHECK (element (&u.many, 2, 2), 10);
  CHECK (element (&u.many, 1, 1), 6);
  variable (2);
  if (var.storage[2] != 7)
    __builtin_abort ();
  return 0;
}
