#include <cstdio>
struct Tracer {
    int data[64]{};
    Tracer() { std::puts("  ctor"); }
    Tracer(const Tracer&) { std::puts("  COPY"); }
    Tracer(Tracer&&) { std::puts("  MOVE"); }
};
Tracer Prvalue()    { return Tracer{}; }
Tracer Named()      { Tracer t; return t; }
Tracer Moved()      { Tracer t; return static_cast<Tracer&&>(t); }
Tracer TwoNamed(bool c) { Tracer a; Tracer b; if (c) return a; return b; }
int main() {
    std::puts("Prvalue:");  { Tracer r = Prvalue(); }
    std::puts("Named:");    { Tracer r = Named(); }
    std::puts("Moved:");    { Tracer r = Moved(); }
    std::puts("TwoNamed:"); { Tracer r = TwoNamed(false); }
    std::printf("sizeof(Tracer) = %zu\n", sizeof(Tracer));
}
