/* PR middle-end/100529 */
/* { dg-do compile } */
/* { dg-options "-fcompare-debug" } */

/* The statements that save and restore the stack for variable-sized temporaries
   need the same locations with and without debug information.  */

int c (int, ...);

void
f (int n)
{
  struct S { int a[n]; } x;
  c (0, &x);
  for (int i = 0; i < 3; i++)
    if (({ struct S t; t = x; t; }).a[2])
      c (1, ({ struct S t; t = x; t; }), ({ if (c (2)) continue; 3; }));
}

void
g (int n)
{
  struct S { int a[n]; } x;
  c (0, &x);
  for (int i = 0; i < 3; i++)
    if (c (1, ({ struct S t; t = x; t; })))
      c (4, ({ struct S t; t = x; t; })) ? c (5) : c (6);
}
