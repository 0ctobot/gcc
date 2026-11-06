/* { dg-lto-do link } */
/* { dg-require-effective-target fpic } */
/* { dg-require-effective-target shared } */
/* { dg-require-alias "" } */
/* { dg-extra-ld-options { -shared } } */
/* { dg-lto-options { { -O2 -flto -fPIC -fno-semantic-interposition -fdump-ipa-cp-details } } } */

/* Calls to z may use a local alias of its definition here.  That alias doesn't
   have the noipa of this declaration, so the call below has to keep using a
   name that does, and nothing may be known about what it returns.  */

int z (int) __attribute__ ((noipa));

int
use (void)
{
  return z (5);
}

/* { dg-final { scan-wpa-ipa-dump-not "localalias" "cp" } } */
