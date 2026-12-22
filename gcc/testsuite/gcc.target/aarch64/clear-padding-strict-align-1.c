/* { dg-do compile } */
/* { dg-options "-O2 -mstrict-align" } */

/* The elements of an array in a packed structure aren't aligned, so the loop
   that clears their padding has to access single bytes.  */

struct in { unsigned char b : 7; unsigned long a; unsigned int c; };
struct __attribute__ ((packed)) out { unsigned char h; struct in m[20]; };

void
clear (struct out *p)
{
  __builtin_clear_padding (p);
}

/* { dg-final { scan-assembler {\tstrb\twzr, } } } */
/* { dg-final { scan-assembler-not {\t(?:ldr|str|ldp|stp|ldrh|strh|ldur|stur)\t} } } */
