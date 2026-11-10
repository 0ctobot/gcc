/* A function pointer field that is only written with the address of one
   function and with copies of the same field of another record of that type is
   still speculated to that function.  Source code and SRA both copy records one
   field at a time.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fdump-ipa-devirt" } */

typedef int (*fn_t) (int);
volatile int sink;

#define DEF(N) \
  struct ops##N { fn_t f; fn_t g; int a; }; \
  struct ops##N tab##N[8], cur##N; \
  int fa##N (int x) { sink = x; return N; } \
  int fb##N (int x) { sink = x + 1; return N; } \
  void init##N (void) \
  { \
    for (int i = 0; i < 8; i++) \
      { \
	tab##N[i].f = fa##N; \
	tab##N[i].g = fb##N; \
      } \
  } \
  int __attribute__ ((noinline)) \
  call##N (int x) { return cur##N.f (x); }

/* The source code copies each field.  */
DEF (1)
void
select1 (int i)
{
  cur1.f = tab1[i].f;
  cur1.a = tab1[i].a;
}

/* SRA copies each field of T.  */
DEF (2)
void
select2 (int i)
{
  struct ops2 t = tab2[i];
  t.a++;
  cur2 = t;
}

/* A pointer from another field can be another function.  */
DEF (3)
void
select3 (int i)
{
  cur3.f = tab3[i].g;
}

/* { dg-final { scan-ipa-dump "-> speculative call call1/\[0-9\]+ => fa1/" "devirt" } } */
/* { dg-final { scan-ipa-dump "-> speculative call call2/\[0-9\]+ => fa2/" "devirt" } } */
/* { dg-final { scan-ipa-dump-times "-> speculative call" 2 "devirt" } } */
