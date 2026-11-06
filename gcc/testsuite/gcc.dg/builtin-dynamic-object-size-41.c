/* { dg-do run } */
/* { dg-options "-O2" } */

/* A pointer at the end of a member or past it that moves on by a variable
   number of bytes is about the data behind the member, so the size is what's
   left of the whole object.  The same goes for a pointer that was moved back so
   far that it may be about the structure around the member.  Stepping back from
   the end leads into the member again.  */

typedef __SIZE_TYPE__ size_t;

struct node
{
  struct node *next, *prev;
};

struct obj
{
  long id;
  struct node node;
  long len;
};

struct buf
{
  struct obj o;
  char text[40];
} b;

struct rec
{
  long id;
  char name[16];
  char rest[40];
} r;

struct vec
{
  char first[16];
  char rest[40];
} v;

char *volatile moved;

#define container_of(ptr, type, member) \
  ((type *) ((char *) (ptr) - __builtin_offsetof (type, member)))

#define bdos(p) __builtin_dynamic_object_size (p, 1)

/* What's left of B behind the node and behind the structure around it.  */
#define BEHIND_NODE \
  (sizeof (b) - __builtin_offsetof (struct obj, node) - sizeof (struct node))
#define BEHIND_OBJ (sizeof (b) - sizeof (struct obj))

/* What's left of R and V behind the member in front of the last one.  */
#define BEHIND_NAME sizeof (r.rest)
#define BEHIND_FIRST sizeof (v.rest)

__attribute__ ((noipa)) size_t
size_behind (size_t off)
{
  struct node *n = &b.o.node;
  char *d = (char *) (n + 1);

  d += off;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_behind_param (struct buf *p, size_t off)
{
  struct node *n = &p->o.node;
  char *d = (char *) (n + 1);

  d += off;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_behind_int (int off)
{
  struct node *n = &b.o.node;

  n++;
  char *d = (char *) n;
  d += off;
  return bdos (d);
}

/* Subtracting a negative offset moves the pointer on as well.  */
__attribute__ ((noipa)) size_t
size_behind_minus (int off)
{
  struct node *n = &b.o.node;
  char *d = (char *) (n + 1);

  d -= off;
  return bdos (d);
}

/* So does adding -LEN if that's positive in a narrower type.  */
__attribute__ ((noipa)) size_t
size_behind_narrow (unsigned int len)
{
  struct node *n = &b.o.node;
  char *d = (char *) (n + 1);
  signed char pad = -len;

  d += pad;
  return bdos (d);
}

/* The front end turns the way back to the structure and to its end into one
   step.  */
__attribute__ ((noipa)) size_t
size_behind_obj (size_t off)
{
  struct node *n = &b.o.node;
  char *d = (char *) container_of (n, struct obj, node) + sizeof (struct obj);

  d += off;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_behind_more (size_t off)
{
  struct node *n = &b.o.node;
  char *d = (char *) (n + 1);

  d += sizeof (long);
  d += off;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_behind_or_not (int behind, size_t off)
{
  struct node *n = &b.o.node;
  char *d = (char *) n;

  if (behind)
    d = (char *) (n + 1);
  d += off;
  return bdos (d);
}

/* An inlined function goes the first half of the way to the end.  */

static inline char *
skip_half (char *p)
{
  return p + sizeof (struct node) / 2;
}

__attribute__ ((noipa)) size_t
size_behind_halves (size_t off)
{
  char *d = skip_half ((char *) &b.o.node);

  d += sizeof (struct node) / 2;
  d += off;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_behind_element (size_t i, size_t off)
{
  char *d = &r.name[i];

  d += sizeof (r.name);
  d += off;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_behind_element_param (struct rec *p, size_t i, size_t off)
{
  char *d = &p->name[i];

  d += sizeof (r.name);
  d += off;
  return bdos (d);
}

/* Only one of the members ends where the constant step leads.  */
__attribute__ ((noipa)) size_t
size_behind_either (int first, size_t off)
{
  char *d = first ? r.name : r.rest;

  d += sizeof (r.name);
  d += off;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_behind_either_element (int first, size_t off)
{
  char *d = first ? &r.name[0] : &r.name[8];

  d += 8;
  d += off;
  return bdos (d);
}

/* An index from the end of the whole object.  */
__attribute__ ((noipa)) size_t
size_from_end (size_t left, size_t off)
{
  char *d = r.name + (sizeof (r.name) + sizeof (r.rest) - left);

  moved = d;
  d += off;
  return bdos (d);
}

/* It's only known at run time how far the node is from the start of the
   structure, as in Linux's rhashtable.  */

static inline void *
node_obj (struct node *n, size_t node_off)
{
  return (char *) n - node_off;
}

__attribute__ ((noipa)) size_t
size_run_time_offset (size_t node_off, size_t off)
{
  char *d = node_obj (&b.o.node, node_off);

  d += off;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_run_time_offset_param (struct buf *p, size_t node_off, size_t off)
{
  char *d = node_obj (&p->o.node, node_off);

  d += off;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_run_time_offset_minus (size_t node_off, long off)
{
  char *d = node_obj (&b.o.node, node_off);

  d -= off;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_run_time_offset_loop (size_t node_off, int off)
{
  char *d = node_obj (&b.o.node, node_off);

  for (int i = 0; i < 4; i++)
    d -= off;
  return bdos (d);
}

/* What's added is never negative, even though it's computed as -LEN.  */
__attribute__ ((noipa)) size_t
size_run_time_offset_pad (size_t node_off, unsigned int len)
{
  char *d = node_obj (&b.o.node, node_off);
  unsigned char pad = -len;

  d += pad;
  return bdos (d);
}

/* The way back to the structure is only one half of a step here.  */

static inline void *
node_obj_at (struct node *n, size_t node_off, size_t off)
{
  return (char *) n - node_off + off;
}

__attribute__ ((noipa)) size_t
size_run_time_offsets (size_t node_off, size_t off)
{
  char *d = node_obj_at (&b.o.node, node_off, off);

  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_run_time_sum (size_t node_off, size_t off)
{
  char *d = (char *) &b.o.node - node_off + off;

  return bdos (d);
}

/* The offset back to the structure is constant, but the place that it starts
   from isn't.  */
__attribute__ ((noipa)) size_t
size_from_third (size_t three, size_t off)
{
  char *d = r.name + three;

  moved = d;
  d = (char *) container_of (d, struct rec, name[3]);
  d += off;
  return bdos (d);
}

/* The array starts where the structure does.  */
__attribute__ ((noipa)) size_t
size_from_first (size_t off)
{
  char *d = &v.first[3];

  moved = d;
  d = (char *) container_of (d, struct vec, first[3]);
  d += off;
  return bdos (d);
}

/* The front end adds the way back to the structure and the way to its rest,
   which leads past the end of the member.  */
__attribute__ ((noipa)) size_t
size_back_from_rest (size_t six, size_t off)
{
  char *d = r.name + six;

  moved = d;
  d = (char *) container_of (d, struct rec, name[6]) + 40;
  moved = d;
  d -= 20;
  moved = d;
  d += off;
  return bdos (d);
}

/* The pointer is back at the start of the member when it leads to the
   structure, no matter how it got there.  */

__attribute__ ((noipa)) size_t
size_skipped (int skip, size_t len, size_t off)
{
  char *d = r.name;

  if (skip)
    {
      d += len;
      moved = d;
      d -= len;
    }

  d = (char *) container_of (d, struct rec, name);
  d += __builtin_offsetof (struct rec, rest);
  d += off;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_moved_back (int c, size_t off)
{
  char *d = (char *) &b.o.node;

  if (c)
    d++;
  else
    d += 2;
  moved = d;
  if (c)
    d--;
  else
    d -= 2;

  d = (char *) container_of (d, struct obj, node);
  d += sizeof (struct obj);
  d += off;
  return bdos (d);
}

/* These stay in the member until the last step.  */

__attribute__ ((noipa)) size_t
size_undone (int c, size_t len)
{
  char *d = r.name;

  if (c)
    d++;
  moved = d;
  if (c)
    d--;
  d += len;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_undone_param (struct rec *p, int c, size_t len)
{
  char *d = p->name;

  if (c)
    d++;
  moved = d;
  if (c)
    d--;
  d += len;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_undone_later (int c, size_t len)
{
  char *d = r.name;

  if (c)
    d += 2;
  moved = d;
  if (!c)
    d += 2;
  moved = d;
  d -= 2;
  moved = d;
  d += len;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_trimmed (struct rec *p, size_t len, size_t more)
{
  char *d = p->name + len;

  d--;
  moved = d;
  d += more;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_trimmed_twice (size_t len)
{
  char *d = r.name + len;

  d -= 2;
  moved = d;
  d++;
  return bdos (d);
}

/* An index isn't a step back, even if something is subtracted in it.  */

__attribute__ ((noipa)) size_t
size_last (unsigned len, size_t more)
{
  char *d = r.name + (len - 1);

  moved = d;
  d += more;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_difference (size_t start, size_t end)
{
  char *d = r.name + (end - start);

  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_right (size_t len, size_t more)
{
  char *d = r.name + (sizeof (r.name) - len);

  moved = d;
  d += more;
  return bdos (d);
}

/* These step back from the end, since none of the lengths is negative.  */

__attribute__ ((noipa)) size_t
size_back (size_t len)
{
  char *d = (char *) (&b.o.node + 1);

  d -= len;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_back_more (size_t len)
{
  char *d = (char *) (&b.o.node + 1);

  d -= len + 1;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_back_even_more (int len)
{
  char *d = (char *) (&b.o.node + 1);

  if (len < 0 || len > 9)
    return 0;
  d -= len + 2;
  return bdos (d);
}

__attribute__ ((noipa)) size_t
size_back_obj (size_t len)
{
  struct node *n = &b.o.node;
  char *d = (char *) container_of (n, struct obj, node) + sizeof (struct obj);

  d -= len;
  return bdos (d);
}

int
main (void)
{
  for (size_t off = 0; off < 8; off++)
    if (size_behind (off) != BEHIND_NODE - off
	|| size_behind_param (&b, off) < BEHIND_NODE - off
	|| size_behind_int (off) != BEHIND_NODE - off
	|| size_behind_minus (-off) != BEHIND_NODE - off
	|| size_behind_narrow (256 - off) != BEHIND_NODE - off
	|| size_behind_obj (off) != BEHIND_OBJ - off
	|| size_behind_more (off) != BEHIND_NODE - sizeof (long) - off
	|| size_behind_or_not (1, off) != BEHIND_NODE - off
	|| size_behind_or_not (0, off) < sizeof (struct node) - off
	|| size_behind_halves (off) != BEHIND_NODE - off
	|| size_behind_element (0, off) != BEHIND_NAME - off
	|| size_behind_element_param (&r, 0, off) < BEHIND_NAME - off
	|| size_behind_either (1, off) != BEHIND_NAME - off
	|| size_behind_either (0, off) < sizeof (r.rest) - 16 - off
	|| size_behind_either_element (0, off) != BEHIND_NAME - off
	|| size_behind_either_element (1, off) < 8 - off
	|| size_from_end (20, off) != 20 - off
	|| size_moved_back (0, off) != BEHIND_OBJ - off
	|| size_moved_back (1, off) != BEHIND_OBJ - off
	|| size_skipped (0, 3, off) != BEHIND_NAME - off
	|| size_skipped (1, 3, off) != BEHIND_NAME - off)
      __builtin_abort ();

  /* The structure around the member starts in front of it.  */
  size_t node_off = __builtin_offsetof (struct obj, node);
  for (size_t off = 0; off < sizeof (v); off += 9)
    if (size_run_time_offset (node_off, off) != sizeof (b) - off
	|| size_run_time_offset_param (&b, node_off, off) < sizeof (b) - off
	|| size_run_time_offset_minus (node_off, -off) != sizeof (b) - off
	|| size_run_time_offset_loop (node_off, -(off / 9))
	   != sizeof (b) - 4 * (off / 9)
	|| size_run_time_offset_pad (node_off, -off) != sizeof (b) - off
	|| size_run_time_offsets (node_off, off) != sizeof (b) - off
	|| size_run_time_sum (node_off, off) != sizeof (b) - off
	|| size_from_third (3, off) != sizeof (r) - off
	|| size_from_first (off) != sizeof (v) - off)
      __builtin_abort ();

  for (size_t off = 0; off < sizeof (r) - 20; off++)
    if (size_back_from_rest (6, off) != sizeof (r) - 20 - off)
      __builtin_abort ();

  for (int c = 0; c < 2; c++)
    if (size_undone (c, 13) != 3
	|| size_undone (c, 20) != 0
	|| size_undone_param (&r, c, 13) != 3
	|| size_undone_param (&r, c, 20) != 0
	|| size_undone_later (c, 13) != 3
	|| size_undone_later (c, 20) != 0)
      __builtin_abort ();

  if (size_trimmed (&r, 6, 3) != 8
      || size_trimmed (&r, 6, 12) != 0
      || size_trimmed_twice (6) != 11
      || size_trimmed_twice (17) != 0
      || size_last (5, 2) != 10
      || size_last (5, 20) != 0
      || size_difference (3, 7) != 12
      || size_difference (3, 30) != 0
      || size_right (5, 2) != 3
      || size_right (5, 6) != 0)
    __builtin_abort ();

  for (size_t len = 1; len < 4; len++)
    if (size_back (len) != len
	|| size_back_more (len) != len + 1
	|| size_back_even_more (len) != len + 2
	|| size_back_obj (len) < len)
      __builtin_abort ();
}
