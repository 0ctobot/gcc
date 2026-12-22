/* { dg-do run } */

/* A few bytes with padding bits, followed by an array that is large enough to
   be cleared by a loop.  Clearing the padding of the last partial word before
   the loop must not touch the first element.  */

struct B { unsigned char x : 3; };
struct E { int a; char b; };
struct S { struct B b[3]; struct E e[200]; } __attribute__ ((packed));
struct T { struct E z[8]; struct B b[3]; struct E e[200]; }
  __attribute__ ((packed));

struct S s;
struct T t;

#define TEST(V)						\
  do							\
    {							\
      __builtin_memset (&V, 0xff, sizeof (V));		\
      __builtin_clear_padding (&V);			\
      for (int i = 0; i < 3; i++)			\
	if (V.b[i].x != 7)				\
	  __builtin_abort ();				\
      for (int i = 0; i < 200; i++)			\
	if (V.e[i].a != -1 || V.e[i].b != (char) -1)	\
	  __builtin_abort ();				\
    }							\
  while (0)

int
main ()
{
  TEST (s);
  TEST (t);
  return 0;
}
