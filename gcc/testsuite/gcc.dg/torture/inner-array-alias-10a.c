/* { dg-do run } */
/* { dg-additional-options "-Wno-stringop-overflow" } */
/* { dg-additional-sources "inner-array-alias-10b.c" } */

/* The size of the extern declaration of h doesn't include the elements that
   the definition in inner-array-alias-10b.c gives the flexible array data.
   An access through a pointer that's larger than this size can still touch
   those elements, so the last load in each function below can't use the value
   that was stored before the access.  */

struct hdr { int n; char data[]; };
extern struct hdr h;
extern char *get_data (void);

typedef long long __attribute__((may_alias, aligned (4))) aliasing_ll;
struct block { char b[16]; } zeros;

__attribute__((noipa)) int
store_constant_index (aliasing_ll *p)
{
  h.data[0] = 1;
  *p = 0;
  return h.data[0];
}

__attribute__((noipa)) int
store_variable_index (aliasing_ll *p, int i)
{
  h.data[i] = 1;
  *p = 0;
  return h.data[i];
}

__attribute__((noipa)) int
copy_constant_index (struct block *p)
{
  h.data[3] = 1;
  *p = zeros;
  return h.data[3];
}

__attribute__((noipa)) int
copy_variable_index (struct block *p, int i)
{
  h.data[i] = 1;
  *p = zeros;
  return h.data[i];
}

int
main (void)
{
  char *data = get_data ();
  if (store_constant_index ((aliasing_ll *) data) != 0
      || store_variable_index ((aliasing_ll *) data, 1) != 0
      || copy_constant_index ((struct block *) data) != 0
      || copy_variable_index ((struct block *) data, 5) != 0)
    __builtin_abort ();
  return 0;
}
