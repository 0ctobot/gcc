/* PR tree-optimization/128917 */
/* { dg-do run } */
/* { dg-options "-O2 -fgimple" } */

/* The unknown string is an operand of a COND_EXPR that's a PHI argument.  */

int __GIMPLE (ssa,startwith ("pre")) __attribute__ ((noipa))
f (int a, int b, char *s, char *q)
{
  char *p;
  char *c;
  char *l;
  int r;
  _Bool t;

  __BB(2):
  __builtin_memcpy (q_1(D), _Literal (char *) &"abcd",
		    _Literal (__SIZE_TYPE__) 4);
  if (b_2(D) != 0)
    goto __BB3;
  else
    goto __BB4;

  __BB(3):
  t_3 = a_4(D) != 0;
  l_5 = _Literal (char *) &"abcdef";
  c_6 = t_3 ? s_7(D) : l_5;
  goto __BB4;

  __BB(4):
  p_8 = __PHI (__BB2: q_1(D), __BB3: c_6);
  r_9 = __builtin_snprintf (_Literal (char *) 0, _Literal (__SIZE_TYPE__) 0,
			    _Literal (char *) &"%.5s", p_8);
  t_10 = r_9 < 4;
  r_11 = (int) t_10;
  return r_11;
}

int
main (void)
{
  char buf[16] = "xxxxxxxx";

  if (f (1, 1, "", buf) != 1
      || f (0, 1, "", buf) != 0
      || f (1, 0, "", buf) != 0)
    __builtin_abort ();
  return 0;
}
