/* PR tree-optimization/113662 */
/* { dg-do run } */

/* Each loop also steps an integer that starts at the difference between the
   addresses of two objects.  IVOPTs must not base an access to A on a pointer
   that it computes from A and this difference, since the result is the address
   of the other object.  If the difference is hidden, that pointer must at least
   not have the points-to information of A.  */

typedef __UINTPTR_TYPE__ uintptr_t;
struct s { int x, y; };

struct s g[24];
char gc[32];
long gl[16];
uintptr_t out[64];
char *outp[64];

/* The difference is visible, stores.  */

__attribute__ ((noipa)) int
f1 (int n)
{
  struct s a[24], b[24];

  __asm__ ("" : : "r" (b) : "memory");
  a[8].x = 0;
  b[8].x = 0;
  uintptr_t o = (uintptr_t) a - (uintptr_t) b;
  for (long i = 0; i < n; i++)
    {
      a[i + 1].x = i + 5;
      out[i] = o;
      o += sizeof (struct s);
    }
  return a[8].x + b[8].x;
}

/* The same with a loop that counts down.  */

__attribute__ ((noipa)) int
f2 (struct s *q, int n)
{
  struct s a[24];

  a[8].x = 0;
  q[8].x = 1;
  uintptr_t o = (uintptr_t) a - (uintptr_t) q + n * sizeof (struct s);
  for (long i = n; i > 0; i--)
    {
      a[i].x = i + 5;
      out[i] = o;
      o -= sizeof (struct s);
    }
  return a[8].x + q[8].x * 32;
}

/* The difference is visible, loads.  */

__attribute__ ((noipa)) int
f3 (struct s *q, int n)
{
  struct s a[24];
  int r = 0;

  for (int i = 0; i < 24; i++)
    {
      a[i].x = 1;
      __asm__ ("" : "+r" (i));
    }
  uintptr_t o = (uintptr_t) a - (uintptr_t) q;
  a[4].x = 50;
  q[4].x = 9;
  for (long i = 0; i < n; i++)
    {
      r += a[i + 1].x;
      out[i] = o;
      o += sizeof (struct s);
    }
  return r;
}

/* The difference is part of the index.  */

__attribute__ ((noipa)) int
f4 (char *b, int n)
{
  char a[32];

  a[8] = 0;
  b[8] = 1;
  uintptr_t d = (uintptr_t) b - (uintptr_t) a;
  long i = -(long) d;
  long end = i + n;
  int k = 1;
  do
    a[d + i + 1] = k++;
  while (++i < end);
  return a[8] + b[8] * 16;
}

/* The difference is hidden, and the function computes the address of the other
   object from it.  */

__attribute__ ((noipa)) int
f5 (struct s *q, int n)
{
  struct s a[24];

  a[8].x = 0;
  q[0].x = 1;
  uintptr_t d = (uintptr_t) a - (uintptr_t) q;
  __asm__ ("" : "+r" (d));
  uintptr_t o = d;
  long i = 0;
  do
    {
      a[i + 1].x = i + 5;
      out[i] = o;
      o += sizeof (struct s);
    }
  while (++i < n);
  ((struct s *) ((uintptr_t) a - d))[0].x = 5;
  return q[0].x + a[8].x;
}

/* Nested loops, in which IVOPTs makes the address of GC[j - d] from an integer
   and adds two hidden differences to the address of A.  */

__attribute__ ((noipa)) int
f6 (uintptr_t n, uintptr_t n2)
{
  char a[64];
  int r = 0;

  for (int i = 0; i < 64; i++)
    a[i] = 3;
  __asm__ ("" : : "r" (a) : "memory");
  uintptr_t d = (uintptr_t) gc - (uintptr_t) a;
  uintptr_t m = (uintptr_t) a - (uintptr_t) gc;
  __asm__ ("" : "+r" (d));
  __asm__ ("" : "+r" (m));
  for (uintptr_t j = d; j != d + n; j++)
    {
      gc[j + (uintptr_t) a - (uintptr_t) gc] = 5;
      int x = a[7];
      for (uintptr_t i = m; i != m + n2; i++)
	a[j + i] = j - d + 9;
      r = r * 3 + a[7] + x;
    }
  return r;
}

__attribute__ ((noipa)) uintptr_t
diff (void *p, void *q)
{
  return (uintptr_t) p - (uintptr_t) q;
}

/* The same with the differences from another function and a pointer to the
   other object.  */

__attribute__ ((noipa)) int
f7 (char *q, uintptr_t n, uintptr_t n2)
{
  char a[64];
  int r = 0;

  for (int i = 0; i < 64; i++)
    a[i] = 3;
  uintptr_t d = diff (q, a), m = diff (a, q);
  for (uintptr_t j = d; j != d + n; j++)
    {
      q[j + (uintptr_t) a - (uintptr_t) q] = 5;
      int x = a[7];
      for (uintptr_t i = m; i != m + n2; i++)
	a[j + i] = j - d + 9;
      r = r * 3 + a[7] + x;
    }
  return r;
}

/* The outer loop also stores the address of GL[t] as an integer.  */

#define AT(p, off) (*(long *) ((char *) (p) + (off)))

__attribute__ ((noipa)) long
f8 (uintptr_t n, uintptr_t n2)
{
  long a[16], r = 0;
  uintptr_t s = sizeof (long);

  for (int i = 0; i < 16; i++)
    a[i] = gl[i] = 3;
  uintptr_t d = diff (gl, a), m = diff (a, gl);
  for (uintptr_t j = d, t = 0; t < n; t++, j += s)
    {
      uintptr_t i = m;
      do
	{
	  AT (a, j + i) = 9;
	  AT (a, j + i + s) ^= r;
	  i += s;
	}
      while (i != m + n2 * s);
      long y = gl[1];
      out[t] = j + (uintptr_t) a;
      AT (gl, j + (uintptr_t) a - (uintptr_t) gl) = 5;
      r = r * 3 + y + gl[1];
    }
  return r;
}

/* The address of GC[j - d] is made of three pointers.  */

__attribute__ ((noipa)) int
f9 (uintptr_t n, uintptr_t n2)
{
  char a[64];
  int r = 0;

  for (int i = 0; i < 64; i++)
    a[i] = 3;
  uintptr_t d = diff (gl, a), m = diff (a, gc);
  for (uintptr_t j = d; j != d + n; j++)
    {
      gc[j + (uintptr_t) a - (uintptr_t) gl] = 5;
      int x = a[7];
      for (uintptr_t i = m; i != m + n2; i++)
	a[j + (uintptr_t) gc - (uintptr_t) gl + i] = j - d + 9;
      r = r * 3 + a[7] + x;
    }
  return r;
}

/* The loop only stores the address of GC[j - d].  */

__attribute__ ((noipa)) int
f10 (uintptr_t n, uintptr_t n2)
{
  char a[64];
  int r = 0;

  for (int i = 0; i < 64; i++)
    a[i] = 3;
  uintptr_t d = diff (gc, a), m = diff (a, gc);
  for (uintptr_t j = d; j != d + n; j++)
    {
      outp[j - d] = &gc[j + (uintptr_t) a - (uintptr_t) gc];
      int x = a[7];
      for (uintptr_t i = m; i != m + n2; i++)
	a[j + i] = j - d + 9;
      r = r * 3 + a[7] + x;
    }
  return r;
}

/* The variable that steps through the loop starts at A + d and is only the
   address of A[j + m] together with M.  In the first iteration, it equals J2,
   which the function converts to a pointer to the other object.  */

__attribute__ ((noipa)) int
f11 (char *q, uintptr_t lim, uintptr_t end)
{
  char a[64];
  int r = 0, first = 1;
  uintptr_t d = diff (q, a), m = diff (a, q);
  uintptr_t j = d, j2 = (uintptr_t) a + d;

  do
    {
      a[j + m] = r;
      *(char *) j2 = 7;
      if (first)
	out[0]++;
      first = 0;
      if (j + (uintptr_t) a > lim)
	r++;
      if (j + (uintptr_t) a == lim + 2)
	r++;
      j++;
      j2++;
    }
  while (j + (uintptr_t) a != end);
  return r;
}

/* The same with a constant instead of M.  The other object has to be 256 to 312
   bytes behind A, so return the address of A if there's no other object.  */

__attribute__ ((noipa)) uintptr_t
f12 (char *q, uintptr_t lim, uintptr_t end)
{
  char a[64];
  int r = 0, first = 1;

  __asm__ ("" : : "r" (a) : "memory");
  if (!q)
    return diff (a, 0);
  uintptr_t d = diff (q, a);
  uintptr_t j = d, j2 = (uintptr_t) a + d;

  do
    {
      a[j - 256] = r;
      *(char *) j2 = 7;
      if (first)
	out[0]++;
      first = 0;
      if (j + (uintptr_t) a > lim)
	r++;
      if (j + (uintptr_t) a == lim + 2)
	r++;
      j++;
      j2++;
    }
  while (j + (uintptr_t) a != end);
  return r;
}

/* Both references get a variable that starts at the address of A, although no
   pointer is made from an integer.  */

__attribute__ ((noipa)) uintptr_t
f13 (char *q, uintptr_t lim)
{
  char a[64];
  int r = 0, first = 1;

  __asm__ ("" : : "r" (a) : "memory");
  uintptr_t k = diff (a, 0);
  if (!q)
    return k;
  uintptr_t i = k - (uintptr_t) a, j = k - (uintptr_t) q;

  do
    {
      a[i] = r;
      q[j + 288] = r + 5;
      r++;
      if (first)
	out[0]++;
      first = 0;
      if (i + (uintptr_t) a > lim)
	r++;
      if (i + (uintptr_t) a == lim + 2)
	r++;
      if (j + (uintptr_t) q > lim + 1)
	r++;
      if (j + (uintptr_t) q == lim + 3)
	r++;
      i++;
      j++;
    }
  while (j + (uintptr_t) q != k + 8);
  return r;
}

int
main (void)
{
  char buf[4096];

  if (f1 (8) != 12
      || f2 (g, 8) != 45
      || f3 (g, 8) != 57
      || f4 (gc, 8) != 24
      || f5 (g, 8) != 17
      || f6 (8, 8) != 48097
      || f7 (gc, 8, 8) != 48097
      || f8 (4, 4) != 274
      || f9 (8, 8) != 48097
      || f10 (8, 8) != 48097)
    __builtin_abort ();

  uintptr_t q = (uintptr_t) gc;
  f11 (gc, q + 3, q + 8);
  for (int i = 0; i < 8; i++)
    if (gc[i] != 7)
      __builtin_abort ();

  __asm__ ("" : : "r" (buf) : "memory");
  q = f12 (0, 0, 0) + 256 + 32;
  if (q >= (uintptr_t) buf && q + 8 <= (uintptr_t) buf + sizeof (buf))
    {
      f12 ((char *) q, q + 3, q + 8);
      for (int i = 0; i < 8; i++)
	if (((char *) q)[i] != 7)
	  __builtin_abort ();
    }

  q = f13 (0, 0) + 288;
  if (q >= (uintptr_t) buf && q + 8 <= (uintptr_t) buf + sizeof (buf))
    {
      f13 ((char *) q, 3);
      for (int i = 0; i < 8; i++)
	if (((char *) q)[i] != 5 + 3 * i)
	  __builtin_abort ();
    }
  return 0;
}
