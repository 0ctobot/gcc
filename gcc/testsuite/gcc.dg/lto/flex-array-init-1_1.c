struct nested { long id; struct { int len; char text[]; } msg; };
struct anonymous { long id; struct { int len; char text[]; }; };
union choice { long id; struct { int len; char text[]; } msg; };
union direct { long id; char text[]; };

extern const struct nested nested;
extern const struct anonymous anonymous;
extern const union choice choice;
extern const union direct direct;

int
main (void)
{
  if (__builtin_strcmp (nested.msg.text, "Hello world")
      || __builtin_strcmp (anonymous.text, "Hello world")
      || __builtin_strcmp (choice.msg.text, "Hello world")
      || __builtin_strcmp (direct.text, "Hello world"))
    __builtin_abort ();
  return 0;
}
