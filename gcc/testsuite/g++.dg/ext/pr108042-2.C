// PR c/108042
// { dg-do compile }
// { dg-require-weak "" }
// { dg-options "-O2 -fdeclone-ctor-dtor" }

// The clones of a constructor or destructor call a local function that has
// the common code.  Its weakref attribute means nothing and must not be
// reported.

struct A
{
  A () __attribute__ ((weakref));
  ~A () __attribute__ ((weakref));
};

A::A () {}
A::~A () {}

struct B
{
  virtual ~B () __attribute__ ((weakref));
};

B::~B () {}

// { dg-final { scan-assembler {\.weak[ \t]+_?_ZN1AC[12]Ev} { target { *-*-linux* } } } }
// { dg-final { scan-assembler {\.weak[ \t]+_?_ZN1AD[12]Ev} { target { *-*-linux* } } } }
// { dg-final { scan-assembler {\.weak[ \t]+_?_ZN1BD[012]Ev} { target { *-*-linux* } } } }
