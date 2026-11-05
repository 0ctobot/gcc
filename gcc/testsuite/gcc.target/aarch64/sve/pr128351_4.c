/* PR tree-optimization/128351 */
/* { dg-do run { target aarch64_sve_hw } } */
/* { dg-options "-O3" } */

/* The load of P[0] for the early exit has a gap after it, so the last iteration
   is left to the scalar epilogue.  With just one iteration, there is nothing to
   do for the vector loop, which must not take its count of 0 for one that
   wrapped.  */

#define COPY(NAME, TYPE, COUNT)					\
  __attribute__((noipa)) int					\
  NAME (TYPE *restrict p, TYPE *restrict q, TYPE key, COUNT n)	\
  {								\
    do								\
      {								\
	if (p[0] == key)					\
	  return 1;						\
	q[0] = p[0] + 1;					\
	q[1] = p[1] + 2;					\
	q[2] = p[2] + 3;					\
	q[3] = p[3] + 4;					\
	p += 4;							\
	q += 4;							\
      }								\
    while (--n);						\
    return 0;							\
  }

COPY (short_u8, short, unsigned char)
COPY (short_u16, short, unsigned short)
COPY (short_u32, short, unsigned int)
COPY (short_u64, short, unsigned long)
COPY (int_u8, int, unsigned char)
COPY (int_u16, int, unsigned short)
COPY (int_u32, int, unsigned int)
COPY (int_u64, int, unsigned long)

#define CHECK(NAME, TYPE)					\
  do								\
    {								\
      static TYPE a[1024] __attribute__((aligned (256)));	\
      static TYPE b[1024] __attribute__((aligned (256)));	\
      a[400] = 9;						\
      if (NAME (a, b, 9, 1) != 0)				\
	__builtin_abort ();					\
      for (int i = 0; i < 1024; i++)				\
	if (b[i] != (i < 4 ? i + 1 : 0))			\
	  __builtin_abort ();					\
    }								\
  while (0)

int
main (void)
{
  CHECK (short_u8, short);
  CHECK (short_u16, short);
  CHECK (short_u32, short);
  CHECK (short_u64, short);
  CHECK (int_u8, int);
  CHECK (int_u16, int);
  CHECK (int_u32, int);
  CHECK (int_u64, int);
  return 0;
}
