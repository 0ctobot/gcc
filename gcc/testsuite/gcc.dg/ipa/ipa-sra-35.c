/* { dg-do run } */
/* { dg-options "-O2 -fdump-ipa-sra-details" } */

/* These functions only read r's _Bool under a condition, but the caller loads
   it for them unconditionally.  The byte can have any value when the condition
   is false.  */

struct req { long key; _Bool hit; int n; };

static __attribute__((noinline)) int
hit_or_one (struct req r, int found)
{
  return found ? r.hit : 1;
}

static __attribute__((noinline)) int
miss_or_one (struct req r, int found)
{
  return found ? !r.hit : 1;
}

static __attribute__((noinline)) int
hit_or_one_ptr (const struct req *r, int found)
{
  return found ? r->hit : 1;
}

__attribute__((noipa)) void
lookup (struct req *r, int found)
{
  __builtin_memset (r, 0x5a, sizeof (*r));
  if (found)
    r->hit = 1;
}

int
main (void)
{
  struct req r;

  lookup (&r, 0);
  if (hit_or_one (r, 0) != 1)
    __builtin_abort ();
  if (miss_or_one (r, 0) != 1)
    __builtin_abort ();
  if (hit_or_one_ptr (&r, 0) != 1)
    __builtin_abort ();

  lookup (&r, 1);
  if (hit_or_one (r, 1) != 1)
    __builtin_abort ();
  if (miss_or_one (r, 1) != 0)
    __builtin_abort ();
  if (hit_or_one_ptr (&r, 1) != 1)
    __builtin_abort ();
  return 0;
}

/* { dg-final { scan-ipa-dump-times "Will split parameter 0" 3 "sra" } } */
