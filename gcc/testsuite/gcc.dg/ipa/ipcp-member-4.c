/* { dg-do compile } */
/* { dg-options "-O3 -fdump-ipa-cp-details" } */

/* A constant table reaches drv_run both as the address of the whole table and
   as the address of its first member.  IPA-CP must still find the function
   pointers in the table and turn the indirect calls into direct ones, instead
   of giving up on all of the functions that the table goes through.  */

struct ops
{
  int (*f) (int);
  int v;
};

struct drv
{
  struct ops o;
  int z;
};

struct pdrv
{
  struct drv d;
  int w;
};

static int
sub (int x)
{
  return x * 3 + 1;
}

static int
add (int x)
{
  return x * 5 + 1;
}

static const struct pdrv t1 = { { { sub, 3 }, 5 }, 7 };
static const struct pdrv t2 = { { { add, 4 }, 6 }, 8 };

static __attribute__ ((noinline)) int
run (const struct ops *p, int x)
{
  return p->f (x) + p->v;
}

static __attribute__ ((noinline)) int
drv_run (const struct drv *d, int x)
{
  return run (&d->o, x) + d->z;
}

static __attribute__ ((noinline)) int
pdrv_run (const struct pdrv *p, int x)
{
  return drv_run (&p->d, x) + p->w;
}

int
whole1 (int x)
{
  return pdrv_run (&t1, x);
}

int
whole2 (int x)
{
  return pdrv_run (&t2, x);
}

int
member1 (int x)
{
  return drv_run (&t1.d, x);
}

int
member2 (int x)
{
  return drv_run (&t2.d, x);
}

/* { dg-final { scan-ipa-dump "Discovered an indirect call to a known target \\(\[^\n\]* -> sub/" "cp" } } */
/* { dg-final { scan-ipa-dump "Discovered an indirect call to a known target \\(\[^\n\]* -> add/" "cp" } } */
