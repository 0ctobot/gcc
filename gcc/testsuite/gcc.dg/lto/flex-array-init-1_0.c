/* { dg-lto-do run } */
/* { dg-lto-options { { -O2 -flto } } } */

/* The data for a flexible array member makes these objects larger than their
   types.  Their declarations in the other file don't tell how much larger,
   which isn't a type mismatch.  */

struct nested { long id; struct { int len; char text[]; } msg; };
struct anonymous { long id; struct { int len; char text[]; }; };
union choice { long id; struct { int len; char text[]; } msg; };
union direct { long id; char text[]; };

const struct nested nested = { 1, { 11, "Hello world" } };
const struct anonymous anonymous
  = { .id = 2, .len = 11, .text = "Hello world" };
const union choice choice = { .msg = { 11, "Hello world" } };
const union direct direct = { .text = "Hello world" };
