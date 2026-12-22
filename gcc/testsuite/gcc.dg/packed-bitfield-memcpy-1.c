/* { dg-do run { target { int32plus && size20plus } } } */
/* { dg-options "-O2" } */

/* Reading some bytes of a constant struct gives the same result as reading
   them from memory if they only include the first part of a bit-field.  */

struct S
{
  unsigned char a[5];
  unsigned int f : 19;
  unsigned short g;
} __attribute__ ((packed));

static const struct S s = { { 1, 2, 3, 4, 5 }, 80294, 0x1234 };

#define TEST(TYPE, OFF)							\
  do									\
    {									\
      const char *volatile p = (const char *) &s;			\
      TYPE x, y;							\
      __builtin_memcpy (&x, (const char *) &s + OFF, sizeof (x));	\
      __builtin_memcpy (&y, p + OFF, sizeof (y));			\
      if (x != y)							\
	__builtin_abort ();						\
    }									\
  while (0)

int
main ()
{
  TEST (int, 2);
  TEST (int, 3);
  TEST (int, 4);
  TEST (int, 5);
  TEST (int, 6);
  TEST (short, 4);
  TEST (short, 5);
  TEST (short, 6);
  TEST (short, 7);
  return 0;
}
