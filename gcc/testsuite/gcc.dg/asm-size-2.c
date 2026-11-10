/* Instructions in the function's own section still count toward the size
   of an asm when it also writes to another section.  They also count after
   a character constant for a double quote, which doesn't start a string, and
   however far they're indented.  These helpers thus stay too large for the
   early inliner.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-einline-details --param early-inlining-insns=2" } */

static inline unsigned long
f_long (void)
{
  unsigned long x;
  __asm__ ("1:\tnop %0\n"
	   "\tnop %0\n"
	   "\tnop %0\n"
	   "\tnop %0\n"
	   "\tnop %0\n"
	   "\tnop %0\n"
	   "\tnop %0\n"
	   "\tnop %0\n"
	   "\t.pushsection .patch_table, \"a\"\n"
	   "\t.long 1b - .\n"
	   "\t.popsection\n"
	   : "=r" (x));
  return x;
}

#define NOPS "\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n"
#define SPACES_32 "                                "

static inline unsigned long
f_quote (void)
{
  unsigned long x;
  __asm__ ("\tnop %0, '\"'\n" NOPS : "=r" (x));
  return x;
}

/* The assembler doesn't need the closing quote.  */
static inline unsigned long
f_open_quote (void)
{
  unsigned long x;
  __asm__ ("\tnop %0, '\"\n" NOPS : "=r" (x));
  return x;
}

static inline unsigned long
f_escaped_quote (void)
{
  unsigned long x;
  __asm__ ("\tnop %0, '\\\"'\n" NOPS : "=r" (x));
  return x;
}

#define INDENTED SPACES_32 SPACES_32 SPACES_32 SPACES_32 "nop\n"

static inline unsigned long
f_indent (void)
{
  unsigned long x;
  __asm__ ("\tnop %0\n"
	   INDENTED INDENTED INDENTED INDENTED INDENTED INDENTED INDENTED
	   : "=r" (x));
  return x;
}

unsigned long
g1 (void)
{
  return (f_long () + f_quote () + f_open_quote () + f_escaped_quote ()
	  + f_indent ());
}

unsigned long
g2 (void)
{
  return (f_long () ^ f_quote () ^ f_open_quote () ^ f_escaped_quote ()
	  ^ f_indent ());
}

/* { dg-final { scan-tree-dump-times "will not early inline: \[^\n\]*f_long/" 2 "einline" } } */
/* { dg-final { scan-tree-dump-times "will not early inline: \[^\n\]*f_quote/" 2 "einline" } } */
/* { dg-final { scan-tree-dump-times "will not early inline: \[^\n\]*f_open_quote/" 2 "einline" } } */
/* { dg-final { scan-tree-dump-times "will not early inline: \[^\n\]*f_escaped_quote/" 2 "einline" } } */
/* { dg-final { scan-tree-dump-times "will not early inline: \[^\n\]*f_indent/" 2 "einline" } } */
/* { dg-final { scan-tree-dump-not "Inlining f_\[a-z_\]+/\[0-9\]+ into" "einline" } } */
