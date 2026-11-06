/* PR tree-optimization/128481 */
/* { dg-do compile { target { le && int32plus } } } */
/* { dg-options "-O2 -fdump-tree-bswap" } */

/* A combined load takes the place of one of the loads that it replaces, so it
   may use an address that's live across an abnormal edge.  */

struct insn
{
  unsigned char op;
  unsigned char arg[4] __attribute__ ((aligned (4)));
};

#define ARG(P)					\
  ((unsigned int) (P)->arg[0]			\
   | (unsigned int) (P)->arg[1] << 8		\
   | (unsigned int) (P)->arg[2] << 16		\
   | (unsigned int) (P)->arg[3] << 24)

unsigned int
run (const struct insn *pc, unsigned int acc)
{
  static void *const labels[] = { &&halt, &&add, &&xor, &&skip };

  goto *labels[pc->op];

 add:
  acc += ARG (pc);
  pc++;
  goto *labels[pc->op];

 xor:
  acc ^= ARG (pc);
  pc++;
  goto *labels[pc->op];

 skip:
  pc += ARG (pc);
  goto *labels[pc->op];

 halt:
  return acc;
}

/* { dg-final { scan-tree-dump-times "32 bit load in target endianness found at" 3 "bswap" } } */
