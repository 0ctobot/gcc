/* { dg-do run { target bitint } } */
/* { dg-options "-std=gnu23" } */

/* Loading a _BitInt and storing it back can change the padding bits in its
   byte, so store motion mustn't do that when the loop doesn't store
   anything.  */

union U { unsigned _BitInt(5) b; unsigned char c; };

__attribute__((noipa)) int
store_if_set (const int *set, int n)
{
  union U v[2];
  v[0].c = v[1].c = 0xfa;
  for (int i = 0; i < n; i++)
    if (set[i])
      v[1].b = 1;
  return v[n & 1].c;
}

int
main (void)
{
  static int set[17];

  if (store_if_set (set, 17) != 0xfa)
    __builtin_abort ();
  set[8] = 1;
  if ((store_if_set (set, 17) & 31) != 1)
    __builtin_abort ();
  return 0;
}
