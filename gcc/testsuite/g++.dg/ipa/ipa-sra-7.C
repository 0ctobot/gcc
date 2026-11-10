/* { dg-do compile { target c++17 } } */
/* { dg-options "-O2 -fdump-ipa-sra" } */

/* Inline variables and static members of templates are weak symbols, but they
   are always defined.  As such, reading them unconditionally is safe and
   doesn't prevent a pointer parameter from being replaced with the value it
   points to.  */

struct cfg { long a, b, c; };

inline cfg inline_var { 1, 2, 3 };

struct holder { static inline cfg member { 4, 5, 6 }; };

template<int N> struct tmpl { static cfg member; };
template<int N> cfg tmpl<N>::member = { N, N + 1, N + 2 };

cfg plain { 7, 8, 9 };

[[gnu::noinline]] static long
read_inline_var (cfg *p, bool c)
{
  return c ? p->b : 5;
}

[[gnu::noinline]] static long
read_inline_member (cfg *p, bool c)
{
  return c ? p->b : 6;
}

[[gnu::noinline]] static long
read_template_member (cfg *p, bool c)
{
  return c ? p->b : 7;
}

long
sum (bool x, bool y)
{
  return (read_inline_var (&inline_var, x) + read_inline_var (&plain, y)
	  + read_inline_member (&holder::member, x)
	  + read_inline_member (&plain, y)
	  + read_template_member (&tmpl<3>::member, x)
	  + read_template_member (&plain, y));
}

/* { dg-final { scan-ipa-dump-times "Will split parameter" 3 "sra" } } */
