/* The definition of an extern object can initialize any number of elements in
   a flexible array member that's nested at the end of the object, and so can
   the strong definition that replaces a weak one.  Neither the size of the
   type nor the weak initializer is a limit then.  The definitions are in
   builtin-object-size-weak-2a.c.  */
/* { dg-do run } */
/* { dg-require-weak "" } */
/* { dg-options "-O2 -Wall -Wextra" } */
/* { dg-additional-sources "builtin-object-size-weak-2a.c" } */

typedef __SIZE_TYPE__ size_t;

struct D { int n; char s[]; };
struct S { char name[16]; struct D d; };
union U { int n; struct D d; };

extern struct S es;
extern union U eu;
__attribute__ ((weak)) struct S ws = { "weak", { 5, "hello" } };
__attribute__ ((weak)) union U wu = { .d = { 5, "hello" } };

static struct S ss = { "static", { 5, "hello" } };

/* The strong definitions of these have no elements.  */
__attribute__ ((weak)) struct S zs = { "weak", { 5, "hello" } };
__attribute__ ((weak)) union U zu = { .d = { 5, "hello" } };

#define SIZE(name, expr, type) \
  __attribute__ ((noipa)) size_t \
  name (void) \
  { \
    return __builtin_object_size (expr, type); \
  } \
  __attribute__ ((noipa)) size_t \
  dyn_##name (void) \
  { \
    return __builtin_dynamic_object_size (expr, type); \
  }

SIZE (es_0, es.d.s, 0)
SIZE (es_1, es.d.s, 1)
SIZE (es_d, &es.d, 1)
SIZE (es_obj, &es, 0)
SIZE (es_name, es.name, 1)
SIZE (eu_1, eu.d.s, 1)
SIZE (eu_d, &eu.d, 1)
SIZE (eu_obj, &eu, 0)
SIZE (ws_0, ws.d.s, 0)
SIZE (ws_1, ws.d.s, 1)
SIZE (ws_d, &ws.d, 1)
SIZE (ws_obj, &ws, 0)
SIZE (ws_name, ws.name, 1)
SIZE (wu_1, wu.d.s, 1)
SIZE (wu_d, &wu.d, 1)
SIZE (wu_obj, &wu, 0)
SIZE (ss_1, ss.d.s, 1)
SIZE (ss_d, &ss.d, 1)
SIZE (ss_d_min, &ss.d, 3)
SIZE (zs_2, zs.d.s, 2)
SIZE (zs_3, zs.d.s, 3)
SIZE (zs_d, &zs.d, 3)
SIZE (zs_obj, &zs, 2)
SIZE (zs_name, zs.name, 3)
SIZE (zu_3, zu.d.s, 3)
SIZE (zu_d, &zu.d, 3)
SIZE (zu_obj, &zu, 2)

/* All of these stay within the definitions, so none of them deserves a
   warning.  */
__attribute__ ((noipa)) void
fill (void)
{
  es.d.s[20] = 'x';
  ws.d.s[20] = 'x';
  __builtin_memcpy (eu.d.s, "0123456789", 11);
  __builtin_memcpy (wu.d.s, "0123456789", 11);
}

#define CHECK(name, cond) \
  do \
    { \
      size_t size = name (); \
      if (!(cond)) \
	__builtin_abort (); \
      size = dyn_##name (); \
      if (!(cond)) \
	__builtin_abort (); \
    } \
  while (0)

int
main (void)
{
  if (es.d.n != 31 || eu.d.n != 31 || ws.d.n != 31 || wu.d.n != 31
      || zs.d.n != 0 || zu.d.n != 0)
    __builtin_abort ();

  /* A maximum must cover the 32 bytes of the string in the definition.  The
     structure that ends in the array includes them.  */
  CHECK (es_0, size >= 32);
  CHECK (es_1, size >= 32);
  CHECK (es_d, size >= sizeof es.d + 32);
  CHECK (es_obj, size >= sizeof es + 32);
  CHECK (eu_1, size >= 32);
  CHECK (eu_d, size >= sizeof eu.d + 32);
  CHECK (eu_obj, size >= sizeof eu + 32);
  CHECK (ws_0, size >= 32);
  CHECK (ws_1, size >= 32);
  CHECK (ws_d, size >= sizeof ws.d + 32);
  CHECK (ws_obj, size >= sizeof ws + 32);
  CHECK (wu_1, size >= 32);
  CHECK (wu_d, size >= sizeof wu.d + 32);
  CHECK (wu_obj, size >= sizeof wu + 32);

  /* A static object has the elements of its initializer.  */
  CHECK (ss_1, size == sizeof "hello");
  CHECK (ss_d, size == sizeof ss.d + sizeof "hello");
  CHECK (ss_d_min, size == sizeof ss.d + sizeof "hello");

  /* The other members have the size of their type.  */
  CHECK (es_name, size == 16);
  CHECK (ws_name, size == 16);
  CHECK (zs_name, size == 16);

  /* A minimum mustn't count elements that the definition doesn't have.  */
  CHECK (zs_2, size == 0);
  CHECK (zs_3, size == 0);
  CHECK (zs_d, size == sizeof zs.d);
  CHECK (zs_obj, size == sizeof zs);
  CHECK (zu_3, size == 0);
  CHECK (zu_d, size == sizeof zu.d);
  CHECK (zu_obj, size == sizeof zu);

  fill ();
  if (es.d.s[20] != 'x' || ws.d.s[20] != 'x'
      || __builtin_strcmp (eu.d.s, "0123456789") != 0
      || __builtin_strcmp (wu.d.s, "0123456789") != 0)
    __builtin_abort ();
  return 0;
}
