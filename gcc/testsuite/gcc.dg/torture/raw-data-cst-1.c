/* A run of 65 or more byte constants is a single element of an initializer.
   When such runs overlap, everything that the later one doesn't override has to
   stay, also in other elements of a range that share the run.  */
/* { dg-do run } */

typedef unsigned char u8;

/* The 80 constants from 1 on, and the 70 constants from 101 on.  */
#define A \
  1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, \
  21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, \
  39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, \
  57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, \
  75, 76, 77, 78, 79, 80
#define B \
  101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, \
  115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, \
  129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, \
  143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, \
  157, 158, 159, 160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170

static const u8 a[] = { A };
static const u8 aa[] = { A, A };
static const u8 b[] = { B };

static u8 before[300] = { [100] = A, [60] = B };
static u8 before_one_left[300] = { [71] = B, [60] = A };
static u8 before_and_single[300] = { [100] = A, [90] = 5, [60] = B };
static u8 same_start[300] = { [60] = 9, [100] = A, [60] = B };
static u8 after[300] = { [60] = A, [100] = B };
static u8 inside[300] = { [60] = A, A, [100] = B };
static u8 inside_one_in_front[300] = { [60] = A, [61] = B };
static u8 inside_one_behind[300] = { [60] = A, [69] = B };

struct table { u8 v[90]; int n; };
static struct table range[3] = { [0 ... 2] = { { A }, 7 }, [1].v[40] = 200 };

/* Check that GOT holds the N1 bytes FIRST at S1, overwritten by the N2 bytes
   SECOND at S2.  */
static void
check (const u8 *got, int s1, const u8 *first, int n1,
       int s2, const u8 *second, int n2)
{
  u8 want[300] = {};
  __builtin_memcpy (want + s1, first, n1);
  __builtin_memcpy (want + s2, second, n2);
  if (__builtin_memcmp (got, want, sizeof (want)))
    __builtin_abort ();
}

int
main (void)
{
  check (before, 100, a, 80, 60, b, 70);
  check (before_one_left, 71, b, 70, 60, a, 80);
  check (before_and_single, 100, a, 80, 60, b, 70);
  check (same_start, 100, a, 80, 60, b, 70);
  check (after, 60, a, 80, 100, b, 70);
  check (inside, 60, aa, 160, 100, b, 70);
  check (inside_one_in_front, 60, a, 80, 61, b, 70);
  check (inside_one_behind, 60, a, 80, 69, b, 70);

  for (int i = 0; i < 3; i++)
    {
      struct table want = { .n = 7 };
      __builtin_memcpy (want.v, a, 80);
      if (i == 1)
	want.v[40] = 200;
      if (__builtin_memcmp (range[i].v, want.v, sizeof (want.v))
	  || range[i].n != want.n)
	__builtin_abort ();
    }
  return 0;
}
