/* { dg-do run { target bitint } } */
/* { dg-additional-options "-fno-vect-cost-model" } */

/* If the condition of a store is false, the memory has to stay the same.  This
   includes the bits that the stored type doesn't use, and the other members of
   the structure if it's a bit-field.  */

#define N 64

union u5 { _BitInt (5) b; unsigned char i; };
union u13 { _BitInt (13) b; unsigned short i; };
union v13 { unsigned _BitInt (13) b; unsigned short i; };
union u29 { _BitInt (29) b; unsigned int i; };
union u61 { unsigned _BitInt (61) b; unsigned long long i; };
union f3 { struct { unsigned char a : 1, b : 3, c : 4; }; unsigned char i; };
union f1 { struct { unsigned short a : 5; _Bool b : 1; unsigned short c : 10; };
	   unsigned short i; };

unsigned char cond[N];
int other[N], src[N], ones[N], last;

/* The second function has another store in the conditional block, which keeps
   passes other than if-conversion from making the first one unconditional.  The
   division in the third one keeps the loop from being vectorized, but the
   statements in front of it can be.  */

#define TEST(NAME, UNION, INT)						\
INT NAME##_in[N], NAME##_out[N];					\
__attribute__((noipa)) void						\
NAME##_1 (unsigned char *restrict c, INT *restrict p, INT *restrict q)	\
{									\
  union UNION a[N];							\
  for (int i = 0; i < N; i++)						\
    a[i].i = p[i] ^ 3;							\
  for (int i = 0; i < N; i++)						\
    if (c[i])								\
      a[i].b = 1;							\
  for (int i = 0; i < N; i++)						\
    q[i] = a[i].i ^ 3;							\
}									\
__attribute__((noipa)) void						\
NAME##_2 (unsigned char *restrict c, INT *restrict p, INT *restrict q,	\
	  int *restrict r)						\
{									\
  union UNION a[N];							\
  for (int i = 0; i < N; i++)						\
    a[i].i = p[i] ^ 3;							\
  for (int i = 0; i < N; i++)						\
    {									\
      r[i] = 7;								\
      if (c[i])								\
	{								\
	  a[i].b = 1;							\
	  r[i] = 5;							\
	}								\
    }									\
  for (int i = 0; i < N; i++)						\
    q[i] = a[i].i ^ 3;							\
}									\
__attribute__((noipa)) INT						\
NAME##_3 (unsigned char *restrict c, INT *restrict p, int *restrict r,	\
	  int *restrict s, int *restrict x, int k)			\
{									\
  union UNION a[N / 4];							\
  int res = 1000000;							\
  for (int i = 0; i < N / 4; i++)					\
    a[i].i = p[i] ^ 3;							\
  for (int i = 0; i < N / 4; i++)					\
    {									\
      r[4 * i] = s[4 * i] + 1;						\
      r[4 * i + 1] = s[4 * i + 1] + 2;					\
      r[4 * i + 2] = s[4 * i + 2] + 3;					\
      r[4 * i + 3] = s[4 * i + 3] + 4;					\
      if (c[i])								\
	a[i].b = 1;							\
      res = res / x[i] + 1;						\
    }									\
  last = res;								\
  return a[k].i ^ 3;							\
}									\
void									\
NAME##_check (void)							\
{									\
  for (int i = 0; i < N; i++)						\
    {									\
      union UNION x, y;							\
      x.i = NAME##_out[i] ^ 3;						\
      y.i = NAME##_in[i] ^ 3;						\
      if (cond[i])							\
	y.b = 1;							\
      if (x.b != y.b || (!cond[i] && x.i != y.i))			\
	__builtin_abort ();						\
    }									\
}									\
void									\
NAME (void)								\
{									\
  for (int i = 0; i < N; i++)						\
    NAME##_in[i] = -1 - i * 5;						\
  NAME##_1 (cond, NAME##_in, NAME##_out);				\
  NAME##_check ();							\
  NAME##_2 (cond, NAME##_in, NAME##_out, other);			\
  NAME##_check ();							\
  for (int k = 0; k < N / 4; k++)					\
    NAME##_out[k] = NAME##_3 (cond, NAME##_in, other, src, ones, k);	\
  NAME##_check ();							\
}

TEST (t1, u5, unsigned char)
TEST (t2, u13, unsigned short)
TEST (t3, v13, unsigned short)
TEST (t4, u29, unsigned int)
TEST (t5, u61, unsigned long long)
TEST (t6, f3, unsigned char)
TEST (t7, f1, unsigned short)

int
main (void)
{
  for (int i = 0; i < N; i++)
    {
      cond[i] = i % 3 == 1;
      ones[i] = 1;
    }
  t1 ();
  t2 ();
  t3 ();
  t4 ();
  t5 ();
  t6 ();
  t7 ();
  return 0;
}
