/* A read that starts inside of a run of 65 or more byte constants and goes on
   past its end has to get zeros for everything that the initializer leaves
   out.  */
/* { dg-do run } */

typedef unsigned char u8;
typedef unsigned long long u64;

#define SEVEN 1, 2, 3, 4, 5, 6, 7
#define SEVENTY \
  SEVEN, SEVEN, SEVEN, SEVEN, SEVEN, SEVEN, SEVEN, SEVEN, SEVEN, SEVEN

struct hdr
{
  u8 key[72];
  unsigned int len;
  unsigned int flags;
};

struct bits
{
  u8 key[70];
  u8 low : 4;
  u8 high : 4;
  u8 rest[9];
};

static const struct hdr hdr = { { SEVENTY }, 0, 9 };
static const struct bits bits = { { SEVENTY }, 0, 5, { 0 } };
static const u8 rows[3][72] = { { SEVENTY }, { SEVENTY } };

/* Read eight bytes in a way that can be folded to a constant.  */
#define READ(name, object, offset) \
  __attribute__ ((noipa)) u64 \
  name (void) \
  { \
    u64 word; \
    __builtin_memcpy (&word, (const u8 *) &object + offset, sizeof (word)); \
    return word; \
  }

READ (read_hdr, hdr, 68)
READ (read_bits, bits, 66)
READ (read_row, rows, 67)
READ (read_last_row, rows, 72 + 66)

__attribute__ ((noipa)) unsigned int
sum_hdr (void)
{
  unsigned int sum = 0;

  for (unsigned int i = 0; i < sizeof (hdr); i++)
    sum += ((const u8 *) &hdr)[i];
  return sum;
}

/* Compare WORD to the bytes at P, which are loaded one by one.  */
static void
check (u64 word, const void *p)
{
  const volatile u8 *want = p;
  u8 got[sizeof (word)];

  __builtin_memcpy (got, &word, sizeof (word));
  for (unsigned int i = 0; i < sizeof (word); i++)
    if (got[i] != want[i])
      __builtin_abort ();
}

int
main (void)
{
  check (read_hdr (), (const u8 *) &hdr + 68);
  check (read_bits (), (const u8 *) &bits + 66);
  check (read_row (), (const u8 *) &rows + 67);
  check (read_last_row (), (const u8 *) &rows + 72 + 66);
  if (sum_hdr () != 10 * (1 + 2 + 3 + 4 + 5 + 6 + 7) + 9)
    __builtin_abort ();
}
