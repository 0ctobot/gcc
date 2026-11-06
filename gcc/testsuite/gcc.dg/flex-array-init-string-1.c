/* A string can initialize the flexible array member of a nested struct that's
   at the end of the outer one, whether a compound literal holds it or not.  In
   front of another member, or in an element of an array, the string has to fit
   into the room that's there, as it can in a union with a bigger member.  */
/* { dg-do compile } */
/* { dg-options "-std=gnu11" } */

typedef __WCHAR_TYPE__ wchar_t;
struct S { int a; char s[]; };
struct W { int a; wchar_t s[]; };
struct P { int a; char b; char s[]; };
struct E { int a; struct S s; };
struct M { struct S s; int z; };
struct PM { struct P p; int z; };
union U { struct S s; int x[3]; };
union UW { struct W w; int x[3]; };
struct UE { int a; union U u; };
struct UM { union U u; int z; };
struct UWM { union UW u; int z; };
struct US { union U u; struct S s; };
struct USM { struct US u; int z; };
struct UI { union U u; int n; int i[]; };

struct E e0 = { 1, { 2, "abc" } };
struct E e1 = { 1, (struct S) { 2, "abc" } };
struct E e2 = { .s = { 2, "abc" }, .a = 1 };
struct E e3 = { .s = (struct S) { 2, "abc" }, .a = 1 };
union U e4 = { .s = { 2, "abc" } };
union U e5 = { .s = (struct S) { 2, "abc" } };
struct UE e6 = { 1, { .s = { 2, "abc" } } };
struct UE e7 = { 1, { .s = (struct S) { 2, "abc" } } };
struct US e8 = { { .s = { 1, "abc" } }, { 2, "abcdefghijk" } };
struct UI e9 = { { .s = { 1, "abc" } }, 2, { 3, 4 } };

/* These fit.  */
struct UM f0 = { { .s = { 1, "abcdefg" } }, 2 };
struct UM f1 = { { .s = (struct S) { 1, "abcdefg" } }, 2 };
struct UM f2 = { .z = 2, .u.s = { 1, "abcdefg" } };
struct UWM f3 = { { .w = { 1, L"a" } }, 2 };
struct PM f4 = { { 1, 2, "ab" }, 3 };
struct PM f5 = { (struct P) { 1, 2, "ab" }, 3 };
union U f6[2] = { { .s = (struct S) { 1, "abcdefg" } }, { .x = { 2 } } };
union U f7[]
  = { (union U) { .s = (struct S) { 1, "abcdefg" } }, { .x = { 2 } } };
struct UM f8[1] = { { { .s = (struct S) { 1, "abcdefg" } }, 2 } };
struct USM f9 = { { { .s = { 1, "abcdefg" } }, { 2 } }, 3 };

/* And these don't.  */
struct M m0 = { { 1, "abc" }, 2 }; /* { dg-error "flexible array member in a nested context" } */
struct M m1 = { (struct S) { 1, "abc" }, 2 }; /* { dg-error "flexible array member in a nested context" } */
struct M m2 = { .z = 2, .s = { 1, "abc" } }; /* { dg-error "flexible array member in a nested context" } */
struct M m3 = { { 1, "abc" } }; /* { dg-error "flexible array member in a nested context" } */
struct UM m4 = { { .s = { 1, "abcdefgh" } }, 2 }; /* { dg-error "flexible array member in a nested context" } */
struct UM m5 = { { .s = (struct S) { 1, "abcdefgh" } }, 2 }; /* { dg-error "flexible array member in a nested context" } */
struct UWM m6 = { { .w = { 1, L"ab" } }, 2 }; /* { dg-error "flexible array member in a nested context" } */
struct PM m7 = { { 1, 2, "abc" }, 3 }; /* { dg-error "flexible array member in a nested context" } */
struct USM m8 = { { { .s = { 1, "abc" } }, { 2, "abc" } }, 3 }; /* { dg-error "flexible array member in a nested context" } */
struct S a0[2] = { (struct S) { 1, "abc" }, { 2 } }; /* { dg-error "flexible array member in a nested context" } */
struct S a1[1] = { (struct S) { 1, "abc" } }; /* { dg-error "flexible array member in a nested context" } */
struct S a2[] = { { 2 }, (struct S) { 1, "abc" } }; /* { dg-error "flexible array member in a nested context" } */
struct S a3[2] = { [1] = (struct S) { 1, "abc" } }; /* { dg-error "flexible array member in a nested context" } */
struct S a4[2][1] = { { (struct S) { 1, "abc" } } }; /* { dg-error "flexible array member in a nested context" } */
struct S a5[2] = { [0 ... 1] = (struct S) { 1, "abc" } }; /* { dg-error "flexible array member in a nested context" } */
struct W a7[2] = { (struct W) { 1, L"a" } }; /* { dg-error "flexible array member in a nested context" } */
union U a8[2] = { (union U) { .s = (struct S) { 1, "abcdefgh" } } }; /* { dg-error "flexible array member in a nested context" } */
struct { int n; struct S s[1]; } a9 = { 1, { (struct S) { 1, "abc" } } }; /* { dg-error "flexible array member in a nested context" } */

void
f (void)
{
  static struct S s[2] = { (struct S) { 1, "abc" }, { 2 } }; /* { dg-error "flexible array member" } */
  static struct UM u = { { .s = { 1, "abcdefg" } }, 2 };
  struct S v[2] = { (struct S) { 1, "abc" }, { 2 } }; /* { dg-error "flexible array member" } */
}
