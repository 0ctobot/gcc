/* { dg-do compile { target { { x86_64-*-* aarch64-*-* ia64-*-* powerpc64-*-* } && lp64 } } } */
/* { dg-options "-O2 -fdump-tree-switchlower1" } */

/* When a switch is lowered to several jump tables, the comparisons around a
   table send some values to the default.  Only a table with holes gets a
   share of the default's probability on top of that, and the branch to the
   table has to include that share.  Each switch below has an expected default
   with a probability of 90%, and 24 cases that share the rest evenly.  */

void h (int);

#define C(N) case N: h (N * 3 + 1); break;

/* Neither table has a hole, so neither can reach the default.  */
void
dense (unsigned int x)
{
  switch (__builtin_expect (x, 500))
    {
    C (1) C (2) C (3) C (4) C (5) C (6)
    C (7) C (8) C (9) C (10) C (11) C (12)
    C (1001) C (1002) C (1003) C (1004) C (1005) C (1006)
    C (1007) C (1008) C (1009) C (1010) C (1011) C (1012)
    default: h (0); break;
    }
}

/* Each table has one hole.  A third of the default's probability is above the
   first table, a third is below it, and a third goes through its hole.  The
   part above the first table is split among the second one in the same way.  */
void
holes (unsigned int x)
{
  switch (__builtin_expect (x, 500))
    {
    C (1) C (2) C (3) C (4) C (5) C (6)
    C (7) C (8) C (9) C (10) C (11) C (13)
    C (1001) C (1002) C (1003) C (1004) C (1005) C (1006)
    C (1007) C (1008) C (1009) C (1010) C (1011) C (1013)
    default: h (0); break;
    }
}

/* { dg-final { scan-tree-dump-times ";; GIMPLE switch case clusters: JT:1-12 JT:1001-1012 " 1 "switchlower1" } } */
/* { dg-final { scan-tree-dump-times ";; GIMPLE switch case clusters: JT:1-13 JT:1001-1013 " 1 "switchlower1" } } */
/* { dg-final { scan-tree-dump-times "default: <L\[0-9\]+> \\\[0\\.00%\\\]" 2 "switchlower1" } } */
/* { dg-final { scan-tree-dump-times "case \[0-9\]+: <L\[0-9\]+> \\\[8\\.33%\\\]" 24 "switchlower1" } } */
/* { dg-final { scan-tree-dump-times "case \[0-9\]+: <L\[0-9\]+> \\\[1\\.19%\\\]" 12 "switchlower1" } } */
/* { dg-final { scan-tree-dump-times "case \[0-9\]+: <L\[0-9\]+> \\\[2\\.78%\\\]" 12 "switchlower1" } } */
/* { dg-final { scan-tree-dump-times "goto <bb \[0-9\]+>; \\\[53\\.85%\\\]" 1 "switchlower1" } } */
/* { dg-final { scan-tree-dump-times "goto <bb \[0-9\]+>; \\\[60\\.00%\\\]" 1 "switchlower1" } } */
