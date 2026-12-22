/* A struct or union that holds nothing but a flexible array member has no size.
   A string for such a member has to be emitted all the same.  */
/* { dg-do run } */
/* { dg-options "-std=gnu11" } */

typedef __WCHAR_TYPE__ wchar;
struct F { struct { } e; char s[]; };
struct FW { struct { } e; wchar s[]; };
struct K { int n; struct F f; };
struct KW { char n; struct FW f; };
struct FH { struct { } e; short h[]; };
struct U1 { int n; union { struct F f; struct FH h; }; };
struct U2 { int n; union { struct FH h; struct F f; }; };
struct U3 { int n; union { char s[]; short h[]; }; };
struct U4 { int n; union { struct F f; char pad[16]; } u; int z; };
struct U5 { int n; union { char pad[4]; struct F f; } u; };
struct D { struct F f; };

static const struct K k = { 1, { .s = "abcdefg" } };
struct K vk = { 1, { .s = "abcdefg" } };
struct K l = { 1, (struct F) { .s = "abcdefg" } };
struct KW w = { 1, { .s = L"abcdefg" } };
struct U1 u1 = { 1, { .f = { .s = "abcdefg" } } };
struct U2 u2 = { 1, { .f = { .s = "abcdefg" } } };
struct U3 u3 = { 1, { .s = "abcdefg" } };
struct U4 u4 = { 1, { .f = { .s = "abcdefg" } }, 2 };
struct U5 u5 = { 1, { .f = { .s = "abcdefg" } } };
struct K o = { 1, { .s = "xy" }, .f = { .s = "abcdefg" } };
struct D d = { { .s = "abcdefg" } };
struct K none = { 1, { } };
int after = 3;

__attribute__((noipa)) void
check (const char *p)
{
  if (__builtin_strncmp (p, "abcdefg", 8) != 0)
    __builtin_abort ();
}

__attribute__((noipa)) char
read (const char *p, int i)
{
  return p[i];
}

int
main (void)
{
  check (k.f.s);
  check (vk.f.s);
  check (l.f.s);
  check (u1.f.s);
  check (u2.f.s);
  check (u3.s);
  check (u4.u.f.s);
  check (u5.u.f.s);
  check (o.f.s);
  check (d.f.s);
  if (k.f.s[1] != 'b' || read (k.f.s, 1) != 'b')
    __builtin_abort ();
  if (__builtin_memcmp (w.f.s, L"abcdefg", sizeof (L"abcdefg")) != 0)
    __builtin_abort ();
  if (u4.z != 2 || none.n != 1 || after != 3)
    __builtin_abort ();
  return 0;
}
