/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-tailc-details" } */

/* A length, an offset, or a comparison that's computed from the address of a
   local variable isn't an address.  Using it after the end of the variable's
   scope doesn't keep the variable alive, so the calls below can still reuse
   the stack frame.  */

struct list { struct list *next, *prev; };

int take (long, int);
char *append (char *, int);
void use (void *);

static inline long
length (int val)
{
  char buf[32];
  char *p = append (buf, val);
  p = append (p, val + 1);
  return p - buf;
}

static inline unsigned long
integer_length (int val)
{
  char buf[32];
  char *p = append (buf, val);
  return (__UINTPTR_TYPE__) p - (__UINTPTR_TYPE__) buf;
}

static inline unsigned long
digits (int val)
{
  char buf[32], *end = buf + sizeof (buf), *p = end;
  do
    *--p = '0' + val % 10;
  while (val /= 10);
  use (p);
  return end - p;
}

static inline int
is_empty (int val)
{
  struct list l;
  l.next = l.prev = &l;
  use (&l);
  return l.next == &l;
}

static inline int
misalignment (int val)
{
  char buf[32];
  append (buf, val);
  return (__UINTPTR_TYPE__) buf & 63;
}

static inline unsigned long
padding (int val)
{
  char buf[32];
  append (buf, val);
  return -(__UINTPTR_TYPE__) buf & 63;
}

static inline int
bytes_left (int val)
{
  char buf[32];
  append (buf, val);
  return 63 - ((__UINTPTR_TYPE__) buf & 63);
}

static inline int
bit_offset (int val)
{
  char buf[32];
  append (buf, val);
  return ((__UINTPTR_TYPE__) (buf + 1) & 63) << 3;
}

int f1 (int val) { return take (length (val), val); }
int f2 (int val) { return take (integer_length (val), val); }
int f3 (int val) { return take (digits (val), val); }
int f4 (int val) { return take (is_empty (val), val); }
int f5 (int val) { return take (misalignment (val), val); }
int f6 (int val) { return take (padding (val), val); }
int f7 (int val) { return take (bytes_left (val), val); }
int f8 (int val) { return take (bit_offset (val), val); }

/* { dg-final { scan-tree-dump-times "Found tail call" 8 "tailc" } } */
