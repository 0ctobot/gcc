/* { dg-do run } */
/* { dg-skip-if "mixed endian" { ! { le || be } } } */
/* { dg-require-effective-target int32plus } */

/* The storage order of a struct applies neither to its pointers nor to its
   vectors.  Their bytes used to be swapped in the data of a constant
   initializer, while every load took them to be in native order.  */

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
# define REVERSE "big-endian"
#else
# define REVERSE "little-endian"
#endif

typedef unsigned int v2si __attribute__((vector_size (8)));

#define PTR(N) ((void *) (__UINTPTR_TYPE__) (N))
#define INIT								\
  { PTR (0x1234), { 0x11223344, 2 }, { PTR (3), PTR (0x4567) },		\
    { { 5, 6 }, { 7, 8 } }, 0x55667788 }

struct __attribute__((scalar_storage_order (REVERSE))) s
{
  void *ptr;
  v2si vec;
  void *ptrs[2];
  v2si vecs[2];
  unsigned int num;
};

struct s global = INIT;
struct __attribute__((scalar_storage_order (REVERSE))) outer
{
  int n;
  struct s inner;
  void *ptr;
} nested = { 1, INIT, PTR (0x5678) };

__attribute__((noipa)) void
check (const struct s *p)
{
  unsigned int bytes;

  if (p->ptr != PTR (0x1234))
    __builtin_abort ();
  if (p->vec[0] != 0x11223344 || p->vec[1] != 2)
    __builtin_abort ();
  if (p->ptrs[0] != PTR (3) || p->ptrs[1] != PTR (0x4567))
    __builtin_abort ();
  if (p->vecs[0][0] != 5 || p->vecs[0][1] != 6
      || p->vecs[1][0] != 7 || p->vecs[1][1] != 8)
    __builtin_abort ();

  /* A scalar is still written in the order of the struct.  */
  if (p->num != 0x55667788)
    __builtin_abort ();
  __builtin_memcpy (&bytes, (const char *) p
			    + __builtin_offsetof (struct s, num), 4);
  if (bytes != 0x88776655)
    __builtin_abort ();
}

__attribute__((noipa)) void
check_ptr (void *p)
{
  if (p != PTR (0x5678))
    __builtin_abort ();
}

int
main (void)
{
  struct s local = INIT;

  check (&global);
  check (&nested.inner);
  check_ptr (nested.ptr);
  check (&local);
  return 0;
}
