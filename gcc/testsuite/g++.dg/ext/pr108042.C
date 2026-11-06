// PR c/108042
// { dg-do compile }
// { dg-require-weak "" }

// A weakref without a target means the same as weak.  A constructor or
// destructor is emitted as clones of its declaration, which have to be weak.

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
