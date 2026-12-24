#include <utility>
struct Big { int data[64]; };
Big MakePrvalue() { return Big{}; }
Big MakeNamed() { Big b{}; b.data[0]=1; return b; }
Big TwoNamed(bool c) { Big a{}; Big b{}; a.data[0]=1; b.data[1]=2; if (c) return a; return b; }
Big ReturnParam(Big p) { return p; }
struct Holder { Big big; Big Get() const { return big; } };
Big MoveLocal() { Big b{}; b.data[0]=3; return std::move(b); }
Big MoveParam(Big p) { return std::move(p); }
