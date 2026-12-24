#include <cstdio>
struct Tracer {
    int data[64]{};
    Tracer() { std::puts("  ctor"); }
    Tracer(const Tracer&) { std::puts("  COPY"); }
    Tracer(Tracer&&) { std::puts("  MOVE"); }
};
Tracer FromParam(Tracer p) { return p; }
struct Holder { Tracer t; Tracer Get() const { return t; } };
int main() {
    std::puts("FromParam:"); { Tracer r = FromParam(Tracer{}); }
    Holder h;
    std::puts("Member:");    { Tracer r = h.Get(); }
}
