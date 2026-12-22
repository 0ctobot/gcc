/* { dg-do compile } */
/* { dg-options "-O2" } */

struct D { int n; char s[]; };
struct S { char name[16]; struct D d; };
union U { int n; struct D d; };

#define STR "0123456789012345678901234567890"

/* These define the extern objects of builtin-object-size-weak-2.c.  */
struct S es = { "strong", { 31, STR } };
union U eu = { .d = { 31, STR } };

/* These replace the weak definitions in builtin-object-size-weak-2.c.  */
struct S ws = { "strong", { 31, STR } };
union U wu = { .d = { 31, STR } };
struct S zs = { "strong", { 0 } };
union U zu = { 0 };
