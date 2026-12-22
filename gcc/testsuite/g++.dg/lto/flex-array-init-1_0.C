// { dg-lto-do run }
// { dg-lto-options { { -O2 -flto -std=gnu++20 } } }

// The copied data for the flexible array member makes these objects larger
// than their types.  Their declarations in the other file don't tell how much
// larger, which isn't a type mismatch.

struct flex { int len; char text[]; };
struct nested { long id; flex msg; };
union choice { long id; flex msg; };
struct both { long id; choice c; };
struct tag { };
struct derived : flex, tag { };

constexpr flex hello = { 11, "Hello world" };

extern const nested n = { 1, hello };
extern const choice c = { .msg = hello };
extern const both b = { 1, { .msg = hello } };
extern const flex a[3] = { {}, {}, hello };
extern const derived d = { hello };
