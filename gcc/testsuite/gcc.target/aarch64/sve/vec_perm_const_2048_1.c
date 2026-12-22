/* { dg-do assemble { target aarch64_asm_sve_ok } } */
/* { dg-options "-O3 -msve-vector-bits=2048 --save-temps" } */

/* Each group of 8 elements takes some from A and some from B.  In a shuffle of
   two 2048-bit vectors of bytes, the index of an element in the second one
   doesn't fit in a byte, so these shuffles have to use wider elements.  */

#define N 1024

#define TEST(TYPE)							\
  __attribute__ ((noipa)) void						\
  merge_##TYPE (TYPE *restrict r, TYPE *restrict a, TYPE *restrict b)	\
  {									\
    for (int i = 0; i < N; i += 8)					\
      {									\
	r[i] = a[i + 1];						\
	r[i + 1] = b[i];						\
	r[i + 2] = b[i + 6];						\
	r[i + 3] = a[i + 7];						\
	r[i + 4] = b[i + 3];						\
	r[i + 5] = a[i + 5];						\
	r[i + 6] = a[i];						\
	r[i + 7] = a[i];						\
      }									\
  }

TEST (int)
TEST (long)

/* The same groups as the indices of a shuffle, where M is the index of the
   second vector's first element.  */
#define GROUP(I, M)							\
  I + 1, M + I, M + I + 6, I + 7, M + I + 3, I + 5, I, I
#define GROUPS4(I, M)							\
  GROUP (I, M), GROUP (I + 8, M), GROUP (I + 16, M), GROUP (I + 24, M)
#define GROUPS8(I, M) GROUPS4 (I, M), GROUPS4 (I + 32, M)

typedef int vnx4si __attribute__ ((vector_size (256)));
typedef unsigned char vnx16qi __attribute__ ((vector_size (256)));

__attribute__ ((noipa)) void
shuffle_int (vnx4si *r, vnx4si *a, vnx4si *b)
{
  *r = __builtin_shufflevector (*a, *b, GROUPS8 (0, 64));
}

__attribute__ ((noipa)) void
shuffle_char (vnx16qi *r, vnx16qi *a, vnx16qi *b)
{
  *r = __builtin_shufflevector (*a, *b, GROUPS8 (0, 256), GROUPS8 (64, 256),
				GROUPS8 (128, 256), GROUPS8 (192, 256));
}

/* { dg-final { scan-assembler-not {\ttbl\tz[0-9]+\.b, } } } */
/* { dg-final { scan-assembler {\ttbl\tz[0-9]+\.s, } } } */
/* { dg-final { scan-assembler {\ttbl\tz[0-9]+\.d, } } } */
