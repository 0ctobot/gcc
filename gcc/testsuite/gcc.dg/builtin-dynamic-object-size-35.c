/* { dg-do compile } */
/* { dg-options "-O2" } */

/* A pointer below the start of an allocation has a size of 0 even if the size
   of the allocation can't be worked out, as for a copy of a string that a loop
   walks through.  This constant isn't an expression that the object size pass
   could remove.  */

typedef __SIZE_TYPE__ size_t;

int more (void);

size_t
below (const char *p)
{
  while (more ())
    if (more ())
      p += 3;

  char *q = __builtin_strndup (p, 100) - 1;

  return __builtin_dynamic_object_size (q, 0);
}
