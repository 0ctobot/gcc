/* PR tree-optimization/128672 */
/* { dg-do compile } */
/* { dg-options "-O2 -fwrapv -fdump-tree-fre1" } */

int g;

/* The negation of a constant other than INT_MIN is known not to wrap, so FRE
   computes one division per function here.  */

int f1 (int a) { g = a / 3; return a / -3; }
int f2 (int a) { g = 7 / a; return -7 / a; }

/* A and B may be INT_MIN, and dividing by INT_MIN isn't the same as dividing
   by its negation, so both divisions have to stay.  */

int f3 (int a, int b) { g = a / b; return -a / b; }
int f4 (int a, int b) { g = a / b; return a / -b; }

/* { dg-final { scan-tree-dump-times " / " 6 "fre1" } } */
