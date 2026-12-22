/* { dg-do compile { target { ! ia32 } } } */
/* { dg-options "-O2 -mwaitpkg -mmwait -mmwaitx -mserialize -mrtm -muintr" } */
/* { dg-additional-options "-mtsxldtrk -mwbnoinvd -mpku -mfsgsbase -musermsr" } */
/* { dg-additional-options "-fdump-tree-optimized" } */

/* Another thread or an interrupt handler can change a static variable while a
   loop waits for it.  As such, each loop has to read its variable again right
   after the builtin.  */

#define WAIT(name, ...)							\
  static int var_##name;						\
									\
  void									\
  set_##name (void)							\
  {									\
    var_##name = 1;							\
  }									\
									\
  void									\
  wait_##name (void)							\
  {									\
    while (!var_##name)							\
      __builtin_ia32_##name (__VA_ARGS__);				\
  }

WAIT (tpause, 0, 1000)
WAIT (umwait, 0, 1000)
WAIT (mwait, 0, 0)
WAIT (mwaitx, 0, 0, 0)
WAIT (serialize)
WAIT (xbegin)
WAIT (xend)
WAIT (clui)
WAIT (stui)
WAIT (wbinvd)
WAIT (xsusldtrk)
WAIT (xresldtrk)
WAIT (wbnoinvd)
WAIT (wrpkru, 0)
WAIT (writeeflags_u64, 0)
WAIT (wrfsbase32, 0)
WAIT (wrfsbase64, 0)
WAIT (wrgsbase32, 0)
WAIT (wrgsbase64, 0)
WAIT (uwrmsr, 0, 0)

/* A thread checks its variable once more after it has armed a monitor.  The
   variable doesn't have to be the one that the monitor watches.  */

#define CHECK(name, ...)						\
  static int var_##name;						\
									\
  void									\
  set_##name (void)							\
  {									\
    var_##name = 1;							\
  }									\
									\
  int									\
  check_##name (void *line)						\
  {									\
    int first = var_##name;						\
    __builtin_ia32_##name (__VA_ARGS__);				\
    return first - var_##name;						\
  }

CHECK (monitor, line, 0, 0)
CHECK (monitorx, line, 0, 0)
CHECK (umonitor, line)

/* The thread that gets the interrupt can read what was stored before.  */

static int var_senduipi;

int
get_senduipi (void)
{
  return var_senduipi;
}

void
store_twice_senduipi (unsigned long long index)
{
  var_senduipi = 1;
  __builtin_ia32_senduipi (index);
  var_senduipi = 7;
}

/* { dg-final { scan-assembler {\ttpause[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_tpause\M} } } */
/* { dg-final { scan-assembler {\tumwait[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_umwait\M} } } */
/* { dg-final { scan-assembler {\tmwait[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_mwait\M} } } */
/* { dg-final { scan-assembler {\tmwaitx[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_mwaitx\M} } } */
/* { dg-final { scan-assembler {\tserialize[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_serialize\M} } } */
/* { dg-final { scan-assembler {\txbegin[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_xbegin\M} } } */
/* { dg-final { scan-assembler {\txend[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_xend\M} } } */
/* { dg-final { scan-assembler {\tclui[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_clui\M} } } */
/* { dg-final { scan-assembler {\tstui[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_stui\M} } } */
/* { dg-final { scan-assembler {\twbinvd[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_wbinvd\M} } } */
/* { dg-final { scan-assembler {\txsusldtrk[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_xsusldtrk\M} } } */
/* { dg-final { scan-assembler {\txresldtrk[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_xresldtrk\M} } } */
/* { dg-final { scan-assembler {\twbnoinvd[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_wbnoinvd\M} } } */
/* { dg-final { scan-assembler {\twrpkru[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_wrpkru\M} } } */
/* { dg-final { scan-assembler {\tpopfq[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_writeeflags_u64\M} } } */
/* { dg-final { scan-assembler {\twrfsbase[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_wrfsbase32\M} } } */
/* { dg-final { scan-assembler {\twrfsbase[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_wrfsbase64\M} } } */
/* { dg-final { scan-assembler {\twrgsbase[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_wrgsbase32\M} } } */
/* { dg-final { scan-assembler {\twrgsbase[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_wrgsbase64\M} } } */
/* { dg-final { scan-assembler {\tuwrmsr[^\n]*\n([.][^\n]*\n|\t[.]p2align[^\n]*\n)*\tmovl\tvar_uwrmsr\M} } } */
/* { dg-final { scan-tree-dump-times "= var_monitor;" 2 "optimized" } } */
/* { dg-final { scan-tree-dump-times "= var_monitorx;" 2 "optimized" } } */
/* { dg-final { scan-tree-dump-times "= var_umonitor;" 2 "optimized" } } */
/* { dg-final { scan-tree-dump "var_senduipi = 1;" "optimized" } } */
