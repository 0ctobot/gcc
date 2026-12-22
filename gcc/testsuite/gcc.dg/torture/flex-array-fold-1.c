/* { dg-do run } */

/* The string in the flexible array member of a nested struct goes past the
   size of that struct.  Reads of it used to be folded to zero.  */

struct S { int a; char s[]; };
struct E { int a; struct S s; };
struct F { int a; struct E e; };
union U { struct S s; char pad[16]; short h[8]; };
struct M { int z; union U u; };

static const struct E e = { 1, { 2, "abcdefghijkl" } };
static const struct F f = { 1, { 2, { 3, "abcdefghijkl" } } };
static const struct M m = { 2, { .s = { 1, "abc" } } };

__attribute__((noipa)) int
read (const void *p, int i)
{
  return ((const char *) p)[i];
}

int
main (void)
{
  if (e.s.s[2] != 'c' || f.e.s.s[11] != 'l' || f.e.s.s[12] != 0)
    __builtin_abort ();
  if (m.z != 2 || m.u.s.a != 1)
    __builtin_abort ();

#if __SIZEOF_INT__ == 4
  int i;
  __builtin_memcpy (&i, &e.s.s[4], sizeof i);
  if (__builtin_memcmp (&i, "efgh", sizeof i) != 0)
    __builtin_abort ();
  __builtin_memcpy (&i, (const char *) &e + 6, sizeof i);
  if (((char *) &i)[1] != read (&e, 7) || ((char *) &i)[3] != 'b')
    __builtin_abort ();
#endif

  if (m.u.s.s[1] != 'b'
      || m.u.pad[sizeof (int) + 1] != 'b'
      || m.u.pad[sizeof (int) + 5] != 0)
    __builtin_abort ();
  short h = m.u.h[sizeof (int) / 2];
  if (((char *) &h)[0] != 'a'
      || ((char *) &h)[1] != read (&m.u, sizeof (int) + 1))
    __builtin_abort ();
  return 0;
}
