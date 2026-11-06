extern int z (int) __attribute__ ((weak, noipa));
static int wz (int) __attribute__ ((weakref ("z")));
extern int h (int);

int
g (void)
{
  return wz (1) + (h == z);
}
