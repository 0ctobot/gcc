/* { dg-do run } */
/* { dg-options "-O2" } */

/* A function finds a structure from the address of its member and moves on by a
   variable number of bytes from there.  The pointer isn't in the member anymore
   then, so the size is what's left of the structure, even where the pointer
   lands inside the member or past its end.  */

typedef __SIZE_TYPE__ size_t;

struct work
{
  long data[2];
  void (*fn) (struct work *);
};

struct req
{
  int id;
  struct work w;
  char regs[32];
} r;

struct msg
{
  char hdr[10];
  char name[24];
  char tail[10];
} g;

struct vec
{
  int id;
  char label[20];
  char regs[32];
} v;

static const char src[8] = "1234567";

#define container_of(ptr, type, member) \
  ((type *) ((char *) (ptr) - __builtin_offsetof (type, member)))

#define bdos(p) __builtin_dynamic_object_size (p, 1)
#define bos(p) __builtin_object_size (p, 1)

/* These copy 8 bytes to offset OFF of a structure.  */

__attribute__ ((noipa)) void
copy_param (struct req *rq, size_t off)
{
  struct work *w = &rq->w;
  struct req *q = container_of (w, struct req, w);
  char *d = (char *) q + off;

  __builtin___memcpy_chk (d, src, 8, bdos (d));
}

__attribute__ ((noipa)) void
copy_global (size_t off)
{
  struct work *w = &r.w;
  struct req *q = container_of (w, struct req, w);
  char *d = (char *) q + off;

  __builtin___memcpy_chk (d, src, 8, bdos (d));
}

__attribute__ ((noipa)) void
copy_static_size (size_t off)
{
  struct work *w = &r.w;
  struct req *q = container_of (w, struct req, w);
  char *d = (char *) q + off;

  __builtin___memcpy_chk (d, src, 8, bos (d));
}

/* Both ways start at the same place in the array, but only one of them goes
   back to the structure.  */
__attribute__ ((noipa)) void
copy_either (size_t off, unsigned int i, int whole)
{
  char *base, *d;

  if (whole)
    {
      char *l = v.label + i;
      base = (char *) container_of (l, struct vec, label[i]);
    }
  else
    base = v.label + i;
  d = base + off;

  __builtin___memcpy_chk (d, src, 8, bdos (d));
}

/* The rest return the size at offset OFF of a structure.  */

__attribute__ ((noipa)) size_t
size_global (size_t off)
{
  char *name = g.name;
  struct msg *m = container_of (name, struct msg, name);
  char *d = (char *) m + off;

  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_static (size_t off)
{
  char *name = g.name;
  struct msg *m = container_of (name, struct msg, name);
  char *d = (char *) m + off;

  return bos (d);
}

__attribute__ ((noipa)) size_t
size_param (struct msg *p, size_t off)
{
  char *name = p->name;
  struct msg *m = container_of (name, struct msg, name);
  char *d = (char *) m + off;

  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_loop (int n)
{
  char *name = g.name;
  char *d = (char *) container_of (name, struct msg, name);

  while (n--)
    d += 4;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_merge (size_t off, int c)
{
  char *name = g.name;
  char *m = (char *) container_of (name, struct msg, name);
  char *d;

  if (c)
    d = m + off;
  else
    d = m + 1;
  return bdos (d);
}

/* The offset back to the structure is only constant along with the index.  */
__attribute__ ((noipa)) size_t
size_index (size_t off, size_t i)
{
  char *l = v.label + i;
  struct vec *p = container_of (l, struct vec, label[i]);
  char *d = (char *) p + off;

  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_index_param (struct vec *q, size_t off, size_t i)
{
  char *l = &q->label[i];
  struct vec *p = container_of (l, struct vec, label[i]);
  char *d = (char *) p + off;

  return bdos (d);
}

/* An index that's taken off in a step of its own is negated first.  */
__attribute__ ((noipa)) size_t
size_index_back (size_t off, size_t i)
{
  char *l = v.label + i;
  l -= i;
  struct vec *p = container_of (l, struct vec, label);
  char *d = (char *) p + off;

  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_index_negated (size_t off, size_t i)
{
  size_t n = -i;
  char *l = v.label;
  l += n;
  struct vec *p = container_of (l, struct vec, label[n]);
  char *d = (char *) p + off;

  return bdos (d);
}

/* These stay in the member until the last step or come back to its start.  */

__attribute__ ((noipa)) size_t
size_name (struct msg *p, size_t len)
{
  char *d = p->name + len;

  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_name_before (struct msg *p, size_t len)
{
  char *d = p->name;

  d += len;
  d--;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_name_steps (struct msg *p, size_t len, size_t n)
{
  char *d = p->name + len;

  d -= 4;
  d += n;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_name_back (struct msg *p, size_t len)
{
  char *d = &p->name[3];

  d -= 3;
  d += len;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_name_element (size_t len, size_t i)
{
  char *d = &g.name[8] + i;

  d = d - 4 + i;
  d += len;
  return bdos (d);
}

/* The pointer leaves the member in every iteration, and the sizes in the loop
   still need a definition at the merge then.  */
__attribute__ ((noipa)) size_t
size_loop_merge (int c, int n, size_t off)
{
  struct msg *a = __builtin_malloc (sizeof (*a));
  struct msg *b = __builtin_malloc (n * sizeof (*b));
  char *d = c ? a->name : b->name;
  size_t start = 0, size;

  for (int i = 0; i < n; i++)
    {
      d = (char *) container_of (d, struct msg, name);
      start = bdos (d);
      d += off;
      if (i == c)
	d = a->name;
    }
  size = bdos (d);
  __builtin_free (a);
  __builtin_free (b);
  return start * 100 + size;
}

/* The number of steps makes no difference.  */

#define STEP5(d, i) d += i; d += i; d += i; d += i; d += i
#define STEP25(d, i) \
  STEP5 (d, i); STEP5 (d, i); STEP5 (d, i); STEP5 (d, i); STEP5 (d, i)
#define STEP125(d, i) \
  STEP25 (d, i); STEP25 (d, i); STEP25 (d, i); STEP25 (d, i); STEP25 (d, i)

__attribute__ ((noipa)) size_t
size_name_many_steps (struct msg *p, int i)
{
  char *d = p->name + 5;
  STEP125 (d, i);
  STEP125 (d, i);
  STEP125 (d, i);
  STEP125 (d, i);
  STEP125 (d, i);
  d -= 624 * (long) i;
  return bdos (d);
}

int
main (void)
{
  static const size_t offs[] = { 4, 12, 21, 36 };
  size_t off = __builtin_offsetof (struct req, regs) + 8;

  copy_param (&r, off);
  copy_global (off);
  copy_static_size (off);
  copy_either (__builtin_offsetof (struct vec, regs) + 8, 3, 1);
  if (__builtin_memcmp (r.regs + 8, src, 8) != 0
      || __builtin_memcmp (v.regs + 8, src, 8) != 0)
    __builtin_abort ();

  for (int i = 0; i < 4; i++)
    {
      size_t left = sizeof (g) - offs[i];

      if (size_global (offs[i]) != left
	  || size_static (offs[i]) < left
	  || size_param (&g, offs[i]) < left
	  || size_loop (offs[i] / 4) != sizeof (g) - offs[i] / 4 * 4
	  || size_merge (offs[i], 1) != left
	  || size_index (offs[i], 3) != sizeof (v) - offs[i]
	  || size_index_param (&v, offs[i], 3) < sizeof (v) - offs[i]
	  || size_index_back (offs[i], 3) != sizeof (v) - offs[i]
	  || size_index_negated (offs[i], -3) != sizeof (v) - offs[i])
	__builtin_abort ();
    }
  if (size_merge (0, 0) != sizeof (g) - 1)
    __builtin_abort ();

  /* The last step starts 2 bytes into the structure and goes 12 further.  */
  if (size_loop_merge (0, 3, 12) != (sizeof (g) - 2) * 100 + sizeof (g) - 14)
    __builtin_abort ();

  if (size_name (&g, 23) != 1
      || size_name (&g, 24) != 0
      || size_name (&g, 30) != 0
      || size_name_before (&g, 24) != 1
      || size_name_before (&g, 25) != 0
      || size_name_before (&g, 30) != 0
      || size_name_steps (&g, 6, 21) != 1
      || size_name_steps (&g, 6, 24) != 0
      || size_name_back (&g, 23) != 1
      || size_name_back (&g, 26) != 0
      || size_name_element (17, 1) != 1
      || size_name_element (26, 1) != 0
      || size_name_many_steps (&g, 1) != 18
      || size_name_many_steps (&g, 18) != 1
      || size_name_many_steps (&g, 19) != 0)
    __builtin_abort ();
}
