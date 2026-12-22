/* { dg-do compile } */

int calls;
int weak_var = 5;

int
weak_value (int x)
{
  return x + 4;
}

void
weak_empty (void)
{
  calls++;
}
