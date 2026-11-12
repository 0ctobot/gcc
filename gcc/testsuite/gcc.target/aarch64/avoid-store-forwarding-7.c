/* { dg-do run } */
/* { dg-require-effective-target aarch64_little_endian } */
/* { dg-options "-O2 -favoid-store-forwarding --param=store-forwarding-max-distance=0" } */

/* Like avoid-store-forwarding-8.c, but the bytes go into the low 64 bits of
   one of the two vector registers, or into both registers at once.  Writing
   the low 64 bits on their own clears or loses the high ones, so the rest of
   the register has to be put back as well.  */

typedef __attribute__ ((__vector_size__ (32))) unsigned int V;

unsigned char in[16];
V buf;
V g;

#define INSERT(OFF, LEN)					\
__attribute__ ((noipa)) void					\
insert_##OFF##_##LEN (V *v)					\
{								\
  __builtin_memcpy ((char *) v + OFF, in, LEN);			\
  g *= *v;							\
}

#define CASES(X)						\
  X (1, 2)							\
  X (5, 3)							\
  X (2, 4)							\
  X (3, 5)							\
  X (0, 8)							\
  X (17, 2)							\
  X (19, 4)							\
  X (16, 8)							\
  X (8, 16)							\
  X (0, 16)							\
  X (16, 16)

CASES (INSERT)

static void
check (void (*fn) (V *), int off, int len)
{
  union { V v; unsigned char c[32]; } t;
  unsigned char *b = (unsigned char *) &buf;
  int k;

  for (k = 0; k < 32; k++)
    b[k] = t.c[k] = 0xa0 + k;
  for (k = 0; k < len; k++)
    t.c[off + k] = in[k];
  for (k = 0; k < 8; k++)
    g[k] = 7;

  V expected = t.v * 7;
  fn (&buf);
  for (k = 0; k < 8; k++)
    if (g[k] != expected[k])
      __builtin_abort ();
}

#define CHECK(OFF, LEN) check (insert_##OFF##_##LEN, OFF, LEN);

int
main (void)
{
  for (int k = 0; k < 16; k++)
    in[k] = 5 + 3 * k;

  CASES (CHECK)
  return 0;
}
