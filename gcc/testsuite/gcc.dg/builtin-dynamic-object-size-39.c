/* { dg-do run } */
/* { dg-options "-O2" } */

/* An inlined function turns a pointer to a member of a union into one to
   another member at the same address, and its caller moves on by a variable
   number of bytes.  The size must not be less than what's left of the new
   member then.  Steps inside of an array in a union still get its size.  */

typedef __SIZE_TYPE__ size_t;

struct outer
{
  int id;
  union
  {
    unsigned char v4[4];
    unsigned char v6[16];
  } addr;
  char tail[40];
} o;

#define container_of(ptr, type, member) \
  ((type *) ((char *) (ptr) - __builtin_offsetof (type, member)))

#define bdos(p) __builtin_dynamic_object_size (p, 1)

static inline unsigned char *
to_v6 (unsigned char *p)
{
  return container_of (p, struct outer, addr.v4[1])->addr.v6 + 2;
}

__attribute__ ((noipa)) size_t
size_forward (struct outer *p, size_t n)
{
  unsigned char *d = to_v6 (&p->addr.v4[1]);

  d += n;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_back (struct outer *p, size_t n)
{
  unsigned char *d = to_v6 (&p->addr.v4[1]);

  d -= n;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_global (size_t n)
{
  unsigned char *d = to_v6 (&o.addr.v4[1]);

  d += n;
  return bdos (d);
}

__attribute__ ((noipa)) void
copy_global (size_t n)
{
  unsigned char *d = to_v6 (&o.addr.v4[1]);

  d += n;
  __builtin___memcpy_chk (d, "123456", 7, bdos (d));
}

/* These stay in the same member.  */

__attribute__ ((noipa)) size_t
size_same (struct outer *p, size_t n)
{
  unsigned char *d = p->addr.v6;

  d += n;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_index (struct outer *p, size_t i, size_t n)
{
  unsigned char *d = &p->addr.v6[i];

  d += n;
  return bdos (d);
}

int
main (void)
{
  if (size_forward (&o, 7) < 7
      || size_forward (&o, 1) < 13
      || size_back (&o, 1) < 15
      || size_global (7) < 7
      || size_global (1) < 13)
    __builtin_abort ();

  copy_global (7);
  if (__builtin_memcmp (o.addr.v6 + 9, "123456", 7) != 0)
    __builtin_abort ();

  if (size_same (&o, 10) != 6
      || size_same (&o, 17) != 0
      || size_index (&o, 2, 4) != 10
      || size_index (&o, 2, 13) != 1)
    __builtin_abort ();
}
