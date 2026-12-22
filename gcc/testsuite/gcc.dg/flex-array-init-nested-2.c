/* A string for a flexible array member that's all there is in a struct or union
   needs room like any other.  In front of another member there can be none.  */
/* { dg-do compile } */
/* { dg-options "-std=gnu11" } */

struct F { struct { } e; char s[]; };
struct H { struct { } e; short h[]; };
struct A { int n; struct F f; int z; };
struct B { int n; union { struct F f; struct H h; } u; int z; };
struct C { int n; union { struct F f; char pad[4]; } u; int z; };

struct A a0 = { 1, { }, 2 };
struct A a1 = { 1, { .s = "abc" }, 2 }; /* { dg-error "flexible array member in a nested context" } */
struct B b0 = { 1, { .f = { } }, 2 };
struct B b1 = { 1, { .f = { .s = "abc" } }, 2 }; /* { dg-error "flexible array member in a nested context" } */
struct C c0 = { 1, { .f = { .s = "abc" } }, 2 };
struct C c1 = { 1, { .f = { .s = "abcd" } }, 2 }; /* { dg-error "flexible array member in a nested context" } */
