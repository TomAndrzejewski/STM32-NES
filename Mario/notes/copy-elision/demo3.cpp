#include <cstdio>
struct Tracer {
    Tracer() {}
    Tracer(const Tracer&) { std::puts("  COPY"); }
    Tracer(Tracer&&) { std::puts("  MOVE"); }
};
Tracer Darker(Tracer c) { return c; }
Tracer Pick(bool day) { Tracer sky; Tracer night; return day ? sky : night; }
Tracer PickIf(bool day) { Tracer sky; Tracer night; if (day) return sky; return night; }
Tracer PickOne(bool day) { Tracer r; if (day) { /*sky*/ } else { /*night*/ } return r; }
int main() {
    std::puts("Darker:");  { Tracer r = Darker(Tracer{}); }
    std::puts("Pick ?:");  { Tracer r = Pick(true); }
    std::puts("PickIf:");  { Tracer r = PickIf(true); }
    std::puts("PickOne:"); { Tracer r = PickOne(true); }
}
