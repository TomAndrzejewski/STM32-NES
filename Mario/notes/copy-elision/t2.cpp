struct NoCopy { int d[64]; NoCopy()=default; NoCopy(const NoCopy&)=delete; NoCopy& operator=(const NoCopy&)=delete; };
NoCopy A() { return NoCopy{}; }          // prvalue
NoCopy B() { NoCopy n{}; return n; }     // named
NoCopy x = A();
