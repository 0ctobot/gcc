/* { dg-do compile } */
/* { dg-options "-O3 -fno-tree-loop-distribution -fdump-tree-ifcvt" } */

/* Every iteration of these loops writes the locations of the conditional
   stores, so making those stores unconditional can't undo a store by another
   thread.  */

int g[1024];

static inline void
set (int *p, int i, int v)
{
  p[i] = v;
}

/* The two stores refer to the same location in different ways.  */

void
two_references (const int *restrict c)
{
  for (int i = 0; i < 1024; i++)
    {
      set (g, i, 0);
      if (c[i] > 3)
	g[i] = c[i];
    }
}

struct arms { int first, second; };

/* Each member is written in both arms of its if statement.  */

void
both_arms (struct arms *restrict p, const int *restrict c, int n)
{
  for (int i = 0; i < n; i++)
    {
      if (c[i] > 0)
	p[i].first = 4;
      else
	p[i].first = 3;
      if (c[i] > 1)
	p[i].second = 1;
      else
	p[i].second = 3;
    }
}

struct float_arms { int third, fourth; };

/* The same, but the inverse of these conditions isn't a simple comparison since
   C[I] can be a NaN.  */

void
both_arms_float (struct float_arms *restrict p, const float *restrict c, int n)
{
  for (int i = 0; i < n; i++)
    {
      if (c[i] > 0)
	p[i].third = 4;
      else
	p[i].third = 3;
      if (c[i] > 1)
	p[i].fourth = 1;
      else
	p[i].fourth = 3;
    }
}

struct threaded { int fifth, sixth; };

/* Jump threading skips the second condition if the first one is true, which
   leaves the store of I to SIXTH in one of the arms.  */

void
threaded (struct threaded *restrict p, const int *restrict c, int n)
{
  for (int i = 0; i < n; i++)
    {
      p[i].fifth = c[i];
      if (c[i] > 1)
	p[i].fifth = 1;
      p[i].sixth = i;
      if (c[i] > 0)
	p[i].sixth = 1;
    }
}

/* { dg-final { scan-tree-dump-times "g\\\[i_\[0-9\]+\\\] = _ifc_" 1 "ifcvt" } } */
/* { dg-final { scan-tree-dump-times "first = _ifc_" 1 "ifcvt" } } */
/* { dg-final { scan-tree-dump-times "third = _ifc_" 1 "ifcvt" } } */
/* { dg-final { scan-tree-dump-times "sixth = _ifc_" 1 "ifcvt" } } */
