/* { dg-do compile } */
/* { dg-options "-O2 -fexceptions -fdump-rtl-expand-details" } */

/* An exception leaves the scope of f1a or of f1b, and the handler that runs
   fini for either of them ends the lives of both.  It can be reached from the
   end of f1a's scope through the call in f1b's scope, but f1a isn't live there
   for that reason, and the two buffers can share a stack slot.  */

extern void fill (char *);
extern void init (int *);
extern void fini (int *);

void
f1 (void)
{
  int x __attribute__((cleanup (fini)));
  init (&x);
  {
    char f1a[256];
    fill (f1a);
  }
  {
    char f1b[256];
    fill (f1b);
  }
}

/* { dg-final { scan-rtl-dump {Partition [0-9]+: size 256[^\n]*\n[^\n]*(f1a\tf1b|f1b\tf1a)} "expand" } } */
