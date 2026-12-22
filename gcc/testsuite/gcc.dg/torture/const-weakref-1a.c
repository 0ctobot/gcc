/* { dg-do compile } */

struct s { int a, b; };

extern const int v;
extern const int arr[4];
extern const struct s st;

const int v = 7;
const int arr[4] = { 1, 2, 3, 4 };
const struct s st = { 8, 9 };
