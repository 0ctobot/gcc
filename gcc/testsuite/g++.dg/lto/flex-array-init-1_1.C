struct flex { int len; char text[]; };
struct nested { long id; flex msg; };
union choice { long id; flex msg; };
struct both { long id; choice c; };
struct tag { };
struct derived : flex, tag { };

extern const nested n;
extern const choice c;
extern const both b;
extern const flex a[3];
extern const derived d;

__attribute__((noipa)) void
check (const char *text)
{
  if (__builtin_strcmp (text, "Hello world"))
    __builtin_abort ();
}

int
main ()
{
  check (n.msg.text);
  check (c.msg.text);
  check (b.c.msg.text);
  check (a[2].text);
  check (d.text);
}
