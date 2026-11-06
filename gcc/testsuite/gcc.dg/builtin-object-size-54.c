/* { dg-do run } */
/* { dg-options "-O2" } */

/* A pointer that goes from one member back to the structure around it and on
   to another member can have both steps folded into a single offset.  When a
   variable is added on top of that, the constant part of the offset must still
   tell that the pointer left the first member, or a pointer into the second
   member gets the size of the first one.  The same goes for a pointer that's
   the address of a member on only one of several paths.  The variable can also
   wrap around and bring the pointer back into the first member, which must not
   turn its size into 0.  */

typedef __SIZE_TYPE__ size_t;

#define container_of(ptr, type, member) \
  ((type *) ((char *) (ptr) - __builtin_offsetof (type, member)))

struct hdr
{
  int type, len;
};

struct msg
{
  long id;
  struct hdr hdr;
  char body[120];
  int crc;
};

struct tail
{
  int type;
  short len;
};

struct msg one, arr[4];
char ring[4096] __attribute__ ((aligned (__alignof__ (struct msg))));

static inline char *
payload (struct hdr *h, unsigned int off)
{
  struct msg *m = container_of (h, struct msg, hdr);
  char *b = m->body;

  b += 4;
  return b + off;
}

__attribute__ ((noipa)) size_t
variable (struct msg *m, unsigned int off)
{
  char *p = payload (&m->hdr, off);

  return __builtin_object_size (p, 1);
}

__attribute__ ((noipa)) size_t
buffer (int c)
{
  struct hdr *h = c ? &one.hdr : (struct hdr *) &ring[4000];
  char *p = payload (h, 0);

  return __builtin_object_size (p, 1);
}

__attribute__ ((noipa)) size_t
element (int c)
{
  struct msg *m = arr;
  struct hdr *h = &m->hdr;

  if (c)
    h = (struct hdr *) (m[3].body + 100);

  char *p = payload (h, 0);

  return __builtin_object_size (p, 1);
}

__attribute__ ((noipa)) size_t
wrapped (size_t n)
{
  static struct tail t;
  struct tail *p = &t;
  char *q = (char *) &p->len + n + 6;

  return __builtin_object_size (q, 1);
}

int
main (void)
{
  if (variable (&one, 16) < 120 - 4 - 16)
    __builtin_abort ();
  if (buffer (0) < 120 - 4 || buffer (1) < 120 - 4)
    __builtin_abort ();
  if (element (0) < 120 - 4 || element (1) < 120 - 4)
    __builtin_abort ();
  if (wrapped (-5) < sizeof (short) - 1)
    __builtin_abort ();
  return 0;
}
