/* { dg-do compile { target c++14 } } */
/* { dg-require-weak "" } */
/* { dg-options "-O2 -fdump-ipa-sra" } */

/* A weak variable template that's only declared can be undefined.  Its address
   is null then, so it must not be read before the callee has tested its
   flag.  */

struct cfg { long a, b, c; };

template<int N> extern cfg weak_tmpl __attribute__ ((weak));
template<int N> struct tmpl { static cfg member __attribute__ ((weak)); };

cfg plain { 7, 8, 9 };

[[gnu::noinline]] static long
read_weak_tmpl (cfg *p, bool c)
{
  return c ? p->b : 4;
}

[[gnu::noinline]] static long
read_weak_member (cfg *p, bool c)
{
  return c ? p->b : 5;
}

long
sum (bool x, bool y)
{
  return (read_weak_tmpl (&weak_tmpl<3>, x) + read_weak_tmpl (&plain, y)
	  + read_weak_member (&tmpl<3>::member, x)
	  + read_weak_member (&plain, y));
}

/* { dg-final { scan-ipa-dump-not "Will split parameter" "sra" } } */
