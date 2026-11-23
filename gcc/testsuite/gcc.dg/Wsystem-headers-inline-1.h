#pragma GCC system_header

extern void sink (void *);

static inline __attribute__ ((always_inline)) void
clear (char *p, __SIZE_TYPE__ n)
{
  __builtin_memset (p, 0, n);
}

#define CLEAR(P, N) clear (P, N)

static inline __attribute__ ((always_inline)) void
clear_by_macro (char *p, __SIZE_TYPE__ n)
{
  CLEAR (p, n);
}

void
header_call (void)
{
  char b[4];
  clear (b, 21);
  sink (b);
}

void
header_macro (void)
{
  char b[4];
  CLEAR (b, 22);
  sink (b);
}

void
header_nested (void)
{
  char b[4];
  clear_by_macro (b, 23);
  sink (b);
}
