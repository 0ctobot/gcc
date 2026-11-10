/* { dg-lto-do link } */
/* { dg-skip-if "uses aarch64 register names" { ! aarch64*-*-* } } */
/* { dg-lto-options {{-O2 -flto}} } */
/* { dg-lto-warning "not all LTO inputs use .*-fcall-used-19.*, ignoring" "" { target *-*-* } 0 } */
/* { dg-lto-warning "not all LTO inputs use .*-ffixed-19.*, reserving" "" { target *-*-* } 0 } */

/* The second file is compiled with -fcall-used-x19 and the third one with
   -ffixed-x19.  Reserving x19 in all of the files needs its own warning, since
   the one for the second file only says that its option is ignored.  */

extern int used (int);
extern int fixed (int);

int
main (void)
{
  return used (1) + fixed (2) - 6;
}
