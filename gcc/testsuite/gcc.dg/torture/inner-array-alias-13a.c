/* { dg-do run } */
/* { dg-additional-options "-Wno-stringop-overflow -Wno-lto-type-mismatch" } */
/* { dg-additional-sources "inner-array-alias-13b.c" } */

/* Like inner-array-alias-10a.c, but for variables that end in a [0] or [1]
   array.  inner-array-alias-13b.c defines them with more elements.  */

struct hdr0 { int n; char data[0]; };
struct hdr1 { int n; char data[1]; };
extern struct hdr0 h0;
extern struct hdr1 h1;
extern char *get_data0 (void);
extern char *get_data1 (void);

typedef long long __attribute__((may_alias, aligned (4))) aliasing_ll;
struct block { char b[16]; } zeros;

#define FUNCS(h)						\
__attribute__((noipa)) int					\
store_constant_index_##h (aliasing_ll *p)			\
{								\
  h.data[0] = 1;						\
  *p = 0;							\
  return h.data[0];						\
}								\
								\
__attribute__((noipa)) int					\
store_variable_index_##h (aliasing_ll *p, int i)		\
{								\
  h.data[i] = 1;						\
  *p = 0;							\
  return h.data[i];						\
}								\
								\
__attribute__((noipa)) int					\
copy_variable_index_##h (struct block *p, int i)		\
{								\
  h.data[i] = 1;						\
  *p = zeros;							\
  return h.data[i];						\
}

FUNCS (h0)
FUNCS (h1)

int
main (void)
{
  char *data = get_data0 ();
  if (store_constant_index_h0 ((aliasing_ll *) data) != 0
      || store_variable_index_h0 ((aliasing_ll *) data, 1) != 0
      || copy_variable_index_h0 ((struct block *) data, 5) != 0)
    __builtin_abort ();

  data = get_data1 ();
  if (store_constant_index_h1 ((aliasing_ll *) data) != 0
      || store_variable_index_h1 ((aliasing_ll *) data, 1) != 0
      || copy_variable_index_h1 ((struct block *) data, 5) != 0)
    __builtin_abort ();
  return 0;
}
