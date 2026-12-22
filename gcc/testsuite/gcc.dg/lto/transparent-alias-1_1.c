extern void z (int) __attribute__ ((weak, noreturn));
static void wz (int) __attribute__ ((weakref ("z")));
extern void h (int);

int
g (int i)
{
  if (i)
    wz (i);
  return h == z;
}
