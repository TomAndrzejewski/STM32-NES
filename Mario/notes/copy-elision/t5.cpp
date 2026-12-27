struct NoCopy { int d[64]{}; NoCopy()=default; NoCopy(const NoCopy&)=delete; NoCopy& operator=(const NoCopy&)=delete; };
NoCopy A() { return NoCopy{}; }
NoCopy B() { NoCopy n{}; return n; }
NoCopy C(bool c) { NoCopy x{}; NoCopy y{}; if (c) return x; return y; }
struct Holder { NoCopy pole_; NoCopy Get() const { return pole_; } const NoCopy& Ref() const { return pole_; } };
void Use(const NoCopy&);
void UseAll(Holder& h) { NoCopy local = A(); Use(local); Use(h.Ref()); }
