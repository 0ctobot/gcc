/* The initializer of a [], [0] or [1] member array doesn't tell what an index
   into it loads if the variable has more members behind the array.  */
/* { dg-do run } */
/* { dg-additional-options "-fno-strict-aliasing" } */

struct hdr1 { int n; int d[1]; };
struct hdrf { int n; int d[]; };

static const struct { struct hdr1 h; int storage[4]; } one
  = { { 1, { 2 } }, { 3, 4, 5, 6 } };
static const struct { struct hdrf h; int storage[4]; } flex
  = { { 1 }, { 3, 4, 5, 6 } };
static const struct { int n; int mark[0]; int storage[4]; } zero
  = { 1, {}, { 3, 4, 5, 6 } };

/* Never written, which makes it as good as a constant.  */
static struct { struct hdrf h; int storage[4]; } unwritten
  = { { 1 }, { 3, 4, 5, 6 } };

/* The next element is what follows the array.  */
static const struct { int d[1]; } elts[3] = { { { 1 } }, { { 2 } }, { { 3 } } };

__attribute__((noipa)) int
load_one (int i)
{
  return one.h.d[i];
}

__attribute__((noipa)) int
load_flex (int i)
{
  return flex.h.d[i];
}

__attribute__((noipa)) int
load_zero (int i)
{
  return zero.mark[i];
}

__attribute__((noipa)) int
load_unwritten (int i)
{
  return unwritten.h.d[i] ? unwritten.h.d[i] : -1;
}

__attribute__((noipa)) int
load_next (int i)
{
  return elts[0].d[i];
}

int
main (void)
{
  if (load_one (2) != 4 || load_flex (2) != 5 || load_zero (2) != 5
      || load_unwritten (2) != 5 || load_next (2) != 3)
    __builtin_abort ();
  return 0;
}
