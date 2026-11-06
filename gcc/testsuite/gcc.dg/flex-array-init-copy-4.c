/* A read of a const object is folded when the object is initialized with a copy
   of another one that holds data for a flexible array member.  */
/* { dg-do compile } */
/* { dg-options "-O1 -fdump-tree-optimized" } */

union U { short s[]; char raw[8]; };

static const union U a = { .s = { 0x101, 0x202, 0x303 } };
static const union U b = a;

char
get (void)
{
  return b.raw[4];
}

/* { dg-final { scan-tree-dump "return 3;" "optimized" } } */
