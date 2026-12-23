/* { dg-do compile } */
/* { dg-require-effective-target vect_int } */
/* { dg-require-effective-target vect_condition } */
/* { dg-additional-options "-fno-strict-aliasing" } */

/* A loop that stores a _Bool under a condition can be vectorized without a
   masked store if it can write the old value back.  */

#define N 256

typedef unsigned char u8;

_Bool flags[N];

void
f1 (u8 *restrict a, u8 *restrict p)
{
  for (int i = 0; i < N; i++)
    {
      flags[i] = 0;
      p[i] = 3;
      if (a[i] > 5)
	{
	  flags[i] = 1;
	  p[i] = 5;
	}
    }
}

/* The memory contains something else than a _Bool here.  */

void
f2 (u8 *restrict a, u8 *restrict p, u8 *restrict q)
{
  for (int i = 0; i < N; i++)
    {
      p[i] = a[i];
      q[i] = 3;
      if (a[i] > 5)
	{
	  *(_Bool *) &p[i] = 0;
	  q[i] = 5;
	}
    }
}

u8
f3 (u8 *restrict a)
{
  _Bool b[N];
  u8 r = 0;
  for (int i = 0; i < N; i++)
    b[i] = a[i] > 9;
  for (int i = 0; i < N; i++)
    if (a[i] > 5)
      b[i] = 0;
  for (int i = 0; i < N; i++)
    r += b[i];
  return r;
}

/* { dg-final { scan-tree-dump-times "vectorized 1 loops in function" 2 "vect" } } */
/* { dg-final { scan-tree-dump-times "vectorized 3 loops in function" 1 "vect" } } */
