/* { dg-do run } */
/* { dg-additional-options "-ftrivial-auto-var-init=zero" } */

/* The padding of a local that's zeroed by an option of its function has to
   stay zeroed after the function is inlined into one that is built without the
   option.  The destinations start out filled with 0xa5, so a copy that only
   stores the fields leaves 0xa5 in their padding.  */

#define NONE __attribute__((optimize ("trivial-auto-var-init=uninitialized")))
#define PATTERN __attribute__((optimize ("trivial-auto-var-init=pattern")))
#define PADDING								\
  __attribute__((optimize ("trivial-auto-var-init=uninitialized",	\
			   "zero-init-padding-bits=all")))
#define INLINE static inline __attribute__((always_inline))

/* The alignment of cookie leaves padding after type on every target.  */
struct pad
{
  char type;
  long cookie __attribute__ ((aligned (8)));
  short flags;
};

struct pad buf;

__attribute__((noipa)) void
scribble (void *p)
{
  __builtin_memset (p, 0xa5, sizeof (struct pad));
}

__attribute__((noipa)) void
check (const struct pad *p, char type, long cookie, short flags)
{
  const unsigned char *c = (const unsigned char *) p;
  unsigned long i;

  if (p->type != type || p->cookie != cookie || p->flags != flags)
    __builtin_abort ();
  for (i = 0; i < sizeof (struct pad); i++)
    if (i >= __builtin_offsetof (struct pad, type) + 1
	&& i < __builtin_offsetof (struct pad, cookie))
      {
	if (c[i])
	  __builtin_abort ();
      }
    else if (i >= __builtin_offsetof (struct pad, flags) + sizeof (short))
      {
	if (c[i])
	  __builtin_abort ();
      }
}

/* No initializer.  */
#define FILL(NAME, ATTRS)						\
ATTRS void								\
NAME (struct pad *dst, char type, long cookie, short flags)		\
{									\
  struct pad r;								\
									\
  r.type = type;							\
  r.cookie = cookie;							\
  r.flags = flags;							\
  *dst = r;								\
}

FILL (fill, static)
FILL (fill_inline, INLINE)
FILL (fill_pattern_inline, PATTERN INLINE)

/* An initializer that leaves out some of the fields.  */
#define FILL_INIT(NAME, ATTRS)						\
ATTRS void								\
NAME (struct pad *dst, char type, long cookie, short flags)		\
{									\
  struct pad r = { .type = type };					\
									\
  r.cookie = cookie;							\
  r.flags = flags;							\
  *dst = r;								\
}

FILL_INIT (fill_init, static)
FILL_INIT (fill_init_inline, INLINE)
FILL_INIT (fill_init_padding_inline, PADDING INLINE)

/* A copy of the local.  */
static void
fill_copy (struct pad *dst, char type, long cookie, short flags)
{
  struct pad r, q;

  r.type = type;
  r.cookie = cookie;
  r.flags = flags;
  q = r;
  q.flags++;
  *dst = q;
}

/* Two levels of inlining, and only the innermost function has the option.  */
NONE INLINE void
fill_nested_inline (struct pad *dst, char type, long cookie, short flags)
{
  fill_inline (dst, type, cookie, flags);
}

#define TEST(NAME, FLAGS)						\
  do									\
    {									\
      scribble (&buf);							\
      NAME (&buf, 1, 2, 3);						\
      check (&buf, 1, 2, FLAGS);					\
    }									\
  while (0)

NONE int
main (void)
{
  TEST (fill, 3);
  TEST (fill_inline, 3);
  TEST (fill_pattern_inline, 3);
  TEST (fill_init, 3);
  TEST (fill_init_inline, 3);
  TEST (fill_init_padding_inline, 3);
  TEST (fill_copy, 4);
  TEST (fill_nested_inline, 3);
  return 0;
}
