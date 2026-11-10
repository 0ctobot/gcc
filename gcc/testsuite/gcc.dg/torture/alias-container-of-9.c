/* { dg-do run { target lp64 } } */
/* { dg-additional-options "-fgimple -fno-strict-aliasing" } */

/* Like alias-container-of-1.c, but a COND_EXPR selects the container_of ()
   pointer instead of a PHI.  */

struct list_head { struct list_head *next, *prev; };
struct item { long a; long b; struct list_head node; };

struct list_head head;
struct item it;

int __GIMPLE (ssa)
__attribute__((noipa))
reset_after (int c, struct item *pos)
{
  struct list_head *l;
  struct item *fake;
  struct item *p;
  struct list_head *first;
  struct list_head *now;
  _Bool b;
  int r;

  __BB(2):
  l_1 = &head;
  fake_2 = (struct item *) l_1;
  fake_3 = fake_2 + 18446744073709551600ul;
  b_4 = c_5(D) != 0;
  p_6 = b_4 ? fake_3 : pos_7(D);
  first_8 = p_6->node.next;
  head.next = &head;
  now_9 = p_6->node.next;
  b_10 = first_8 != now_9;
  r_11 = (int) b_10;
  return r_11;
}

int
main (void)
{
  if (reset_after (1, &it) != 1)
    __builtin_abort ();
  return 0;
}
