/* { dg-do compile } */

struct { int n; char data[24]; } h0, h1;

char *
get_data0 (void)
{
  return h0.data;
}

char *
get_data1 (void)
{
  return h1.data;
}
