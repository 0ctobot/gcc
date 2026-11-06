/* PR c/105430 */
/* { dg-do compile } */
/* { dg-options "" } */

/* Going back to a member in front of one with an incomplete type used to crash
   the compiler, so that it didn't report any later error.  */

struct S { int a; struct undef m; int b; }; /* { dg-error "field 'm' has incomplete type" } */
struct S x = { .b = 3, .a = 1 };
struct S y = { .b = 3, .a = 1, .c = 2 }; /* { dg-error "has no member named 'c'" } */
