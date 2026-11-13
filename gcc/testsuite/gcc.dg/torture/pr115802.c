/* PR ipa/115802 */
/* { dg-do run } */

/* Nothing that a noreturn function writes is visible to its callers.  This
   must not change which statics the other functions in the file are taken to
   read, no matter if the noreturn function has a barrier in its body or gets
   inlined.  */

extern void abort (void);

#define NOINLINE __attribute__((noinline, noclone))

static int state;
static int events;
volatile int sink;

/* The callers have to assume that this function reads every static.  */

__attribute__((noreturn, noipa)) void
panic (void)
{
  abort ();
}

NOINLINE __attribute__((noreturn)) void
stop_barrier (void)
{
  for (;;)
    __asm__ volatile ("" : : : "memory");
}

static __attribute__((noreturn)) void
stop_inlined (void)
{
  for (;;)
    sink++;
}

NOINLINE void
maybe_stop (int how)
{
  if (how == 1)
    stop_barrier ();
  if (how == 2)
    stop_inlined ();
}

NOINLINE static void
check (void)
{
  if (state != 1)
    panic ();
  events++;
}

NOINLINE void
run (void)
{
  state = 1;
  check ();
  state = 2;
}

int
main (int argc, char **argv)
{
  maybe_stop (argc > 5);
  run ();
  return events != 1;
}
