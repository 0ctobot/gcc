/* { dg-do compile } */
/* { dg-options "-O3 -fno-tree-loop-distribution -fdump-tree-ifcvt" } */
/* { dg-require-effective-target int32plus } */

/* Adjacent bit-fields are a single memory location, so storing to STATE on
   every iteration doesn't write anything that storing to READY doesn't.  */

struct adjacent { unsigned ready : 1, state : 3, prio : 4, rest : 24; };

void
adjacent (struct adjacent *restrict p, const int *restrict c, int n)
{
  for (int i = 0; i < n; i++)
    {
      p[i].ready = 0;
      if (c[i] > 3)
	p[i].state = 5;
    }
}

/* A zero-width bit-field or another member between two bit-fields makes them
   separate memory locations.  */

struct separated { unsigned first : 7; unsigned : 0; unsigned second : 7; };

void
separated (struct separated *restrict p, const int *restrict c, int n)
{
  for (int i = 0; i < n; i++)
    {
      p[i].first = 0;
      if (c[i] > 3)
	p[i].second = 5;
    }
}

struct bytes { unsigned char first : 4; unsigned char : 0;
	       unsigned char second : 4; };

void
bytes (struct bytes *restrict p, const int *restrict c, int n)
{
  for (int i = 0; i < n; i++)
    {
      p[i].first = 0;
      if (c[i] > 3)
	p[i].second = 5;
    }
}

struct around { unsigned first : 16; unsigned short member;
		unsigned last : 16; };

void
around (struct around *restrict p, const int *restrict c, int n)
{
  for (int i = 0; i < n; i++)
    {
      p[i].first = 0;
      if (c[i] > 3)
	p[i].last = 5;
    }
}

/* Only the store in adjacent() is made unconditional.  */
/* { dg-final { scan-tree-dump-times "_ifc__\[0-9\]+ = _\[0-9\]+ \\? _ifc_" 1 "ifcvt" } } */
