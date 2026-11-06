/* PR tree-optimization/120780 */
/* A negative constant after a loop gives a pointer that the maximum of its
   chain of definitions doesn't follow, so going forward from there can't leave
   a size smaller than what's left in the member.  */
/* { dg-do run } */
/* { dg-options "-O2" } */

struct pkt { char tag[8]; char label[24]; unsigned w[3]; long z; };
struct pkt tbl[5];

struct frame { char head[100]; char body[24]; char tail[300]; } frame;
volatile int selected;

#define bos(p) __builtin_object_size (p, 1)
#define bdos(p) __builtin_dynamic_object_size (p, 1)

__attribute__ ((noipa)) void
back_after_loop (int k)
{
  char *p = tbl[1].label + 3;
  for (int j = 0; j < k; j++)
    p += 1;
  p += -5;
  p += 7;
  if (bos (p) < 19 || bdos (p) < 19)
    __builtin_abort ();
}

/* A loop that only selects a member doesn't step, but the negative constant
   still leaves the member that it selected.  */

__attribute__ ((noipa)) void
back_after_selection (int k)
{
  char *p = tbl[1].label;
  for (int j = 0; j < k; j++)
    if (selected)
      p = tbl[2].label;
  p += -8;
  if (bos (p) < 4 * sizeof (struct pkt) || bdos (p) < 4 * sizeof (struct pkt))
    __builtin_abort ();
}

/* When the negative constant is first looked at, the only member known for P
   can be the one that the constant stays inside of.  */

__attribute__ ((noipa)) void
back_inside_selection (void)
{
  char *p = tbl[4].label + 10, *next, *back;
  for (selected = 1;; selected = 0, p = next)
    {
      next = p;
      if (selected)
	next = frame.body;
      back = p - 8;
      if (!selected)
	break;
    }
  p = selected ? next : back;
  if (bos (p) < 332 || bdos (p) < 332)
    __builtin_abort ();
}

/* A loop that only goes forward keeps the size of the member.  */

__attribute__ ((noipa)) void
forward_loop (int k)
{
  char *p = tbl[1].label + 3;
  for (int j = 0; j < k; j++)
    p += 1;
  p += 7;
  if (bos (p) != 14)
    __builtin_abort ();
}

int
main ()
{
  back_after_loop (0);
  back_after_selection (0);
  back_inside_selection ();
  forward_loop (0);
  return 0;
}
