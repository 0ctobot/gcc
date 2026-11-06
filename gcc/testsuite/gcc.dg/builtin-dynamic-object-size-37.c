/* { dg-do run } */
/* { dg-options "-O2" } */

/* A function steps a pointer from the member of one structure to the member of
   another, and an inlined function then finds the structure from there.  How
   far the steps went has to be known for the size of the new pointer, even if
   the pointer gets copied on the way or if the inlined function returns the
   pointer that it was given.  */

typedef __SIZE_TYPE__ size_t;

struct slot
{
  int id;
  char name[12];
  int z;
} slots[8];

#define NAME_SIZE sizeof (slots[0].name)

#define container_of(ptr, type, member) \
  ((type *) ((char *) (ptr) - __builtin_offsetof (type, member)))

#define bdos(p) __builtin_dynamic_object_size (p, 1)

/* Fail if the maximum size of PTR is less than the LEFT bytes that remain.  */
#define CHECK(ptr, left)						\
  do									\
    {									\
      char *p = (ptr);							\
      if (bdos (p) < (left))						\
	__builtin_abort ();						\
    }									\
  while (0)

/* These take a pointer to name[6].  */

static inline char *
second (char *seventh)
{
  return container_of (seventh, struct slot, name[6])->name + 1;
}

static inline char *
same (char *seventh)
{
  return container_of (seventh, struct slot, name[6])->name + 6;
}

static inline char *
same_or_second (char *seventh, int c)
{
  struct slot *s = container_of (seventh, struct slot, name[6]);

  if (c)
    return s->name + 1;
  return s->name + 6;
}

static inline char *
given_or_same (char *seventh, int c)
{
  if (c)
    return seventh;
  __asm__ volatile ("" : : : "memory");
  return container_of (seventh, struct slot, name[6])->name + 6;
}

__attribute__ ((noipa)) void
copy_after_loop (int k)
{
  char *q = slots[0].name + 6, *hit;

  while (k--)
    q += sizeof (struct slot);
  hit = q;
  CHECK (second (hit), NAME_SIZE - 1);
}

__attribute__ ((noipa)) void
copy_after_step (unsigned int k)
{
  char *q = slots[0].name + 6 + k * sizeof (struct slot);
  char *hit = q;

  CHECK (second (hit), NAME_SIZE - 1);
}

__attribute__ ((noipa)) void
copy_between_steps (unsigned int k, unsigned int l)
{
  char *q = slots[0].name + 6 + k * sizeof (struct slot);
  char *hit = q;

  hit += l * sizeof (struct slot);
  CHECK (second (hit), NAME_SIZE - 1);
}

__attribute__ ((noipa)) void
returned_argument (int k)
{
  char *q = slots[0].name + 6;

  while (k--)
    q += sizeof (struct slot);
  q = __builtin_assume_aligned (q, 2);
  CHECK (second (q), NAME_SIZE - 1);
}

__attribute__ ((noipa)) void
copy_on_one_path (int k, int c)
{
  char *q = slots[0].name + 6 + k * sizeof (struct slot), *hit;

  if (c)
    hit = q;
  else
    hit = slots[1].name + 6;
  CHECK (second (hit), NAME_SIZE - 1);
}

__attribute__ ((noipa)) void
same_after_loop (int k)
{
  char *q = slots[0].name + 6;

  while (k--)
    q += sizeof (struct slot);
  CHECK (same (q), NAME_SIZE - 6);
}

__attribute__ ((noipa)) void
same_after_step (int k)
{
  char *q = slots[0].name + 6 + k * sizeof (struct slot);

  CHECK (same (q), NAME_SIZE - 6);
}

__attribute__ ((noipa)) void
same_from_merge (int k, int c)
{
  char *q = slots[0].name + 6 + k * sizeof (struct slot);

  CHECK (same_or_second (q, c), c ? NAME_SIZE - 1 : NAME_SIZE - 6);
}

__attribute__ ((noipa)) void
same_from_both (int k, int c)
{
  char *q = slots[0].name + 6 + k * sizeof (struct slot);

  CHECK (given_or_same (q, c), NAME_SIZE - 6);
}

__attribute__ ((noipa)) void
fill (int k, const char *src, size_t len)
{
  char *q = slots[0].name + 6, *hit;

  while (k--)
    q += sizeof (struct slot);
  hit = q;
  hit = second (hit);
  __builtin___memcpy_chk (hit, src, len, bdos (hit));
}

/* A copy in the function's own body doesn't hide an overflow.  */

__attribute__ ((noipa)) size_t
past_end (struct slot *s, size_t n)
{
  char *q = s->name + n;
  char *copy = q;

  return bdos (copy + 1);
}

int
main (void)
{
  copy_after_loop (2);
  copy_after_step (2);
  copy_between_steps (1, 1);
  returned_argument (2);
  copy_on_one_path (2, 1);
  same_after_loop (2);
  same_after_step (2);
  same_from_merge (2, 0);
  same_from_merge (2, 1);
  same_from_both (2, 0);
  same_from_both (2, 1);
  fill (2, "abcdefghijk", NAME_SIZE - 1);
  if (__builtin_memcmp (slots[2].name + 1, "abcdefghijk", NAME_SIZE - 1))
    __builtin_abort ();
  if (past_end (&slots[1], NAME_SIZE) != 0)
    __builtin_abort ();
  return 0;
}
