/* { dg-do assemble { target aarch64_asm_sve_ok } } */
/* { dg-options "-O3 --save-temps" } */

/* The multiply-add is done in the unsigned variant of the narrow type.  The
   second factor and the value for the other elements are the same there, but
   they're separate pseudos.  The insn must stay valid when these get the same
   register.  */

#define DEF_LOOPS(NAME, NARROW, WIDE)					\
  __attribute__ ((noipa)) void						\
  add_##NAME (NARROW *restrict r, WIDE *restrict k, WIDE *restrict a,	\
	      WIDE *restrict b, WIDE *restrict c, int n)		\
  {									\
    for (int i = 0; i < n; i++)						\
      r[i] = k[i] == 7 ? c[i] + a[i] * b[i] : b[i];			\
  }									\
									\
  __attribute__ ((noipa)) void						\
  sub_##NAME (NARROW *restrict r, WIDE *restrict k, WIDE *restrict a,	\
	      WIDE *restrict b, WIDE *restrict c, int n)		\
  {									\
    for (int i = 0; i < n; i++)						\
      r[i] = k[i] == 7 ? c[i] - a[i] * b[i] : b[i];			\
  }

#define TEST_ALL(T)							\
  T (s8_s16, signed char, short)					\
  T (s8_s32, signed char, int)						\
  T (s8_s64, signed char, long)						\
  T (s16_s32, short, int)						\
  T (s16_s64, short, long)						\
  T (s32_s64, int, long)						\
  T (u8_s16, unsigned char, short)					\
  T (u16_s32, unsigned short, int)					\
  T (s16_u32, short, unsigned int)

TEST_ALL (DEF_LOOPS)

/* { dg-final { scan-assembler {\tml[as]\tz[0-9]+\.h, p[0-7]/m, } } } */
