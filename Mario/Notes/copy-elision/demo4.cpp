#include <cstdio>
#include <optional>
#include <expected>
struct Tracer {
    int v = 0;
    Tracer() { std::puts("    ctor"); }
    explicit Tracer(int x) : v(x) { std::puts("    ctor(int)"); }
    Tracer(const Tracer& o) : v(o.v) { std::puts("    COPY"); }
    Tracer(Tracer&& o) : v(o.v) { std::puts("    MOVE"); }
};
enum class Error { NotFound };
using Opt = std::optional<Tracer>;
using Exp = std::expected<Tracer, Error>;

Opt O1_TPrvalue()        { return Tracer{1}; }
Opt O2_TNamed()          { Tracer t{2}; return t; }
Opt O3_InPlace()         { return Opt{std::in_place, 3}; }
Opt O4_MakeOptional()    { return std::make_optional<Tracer>(4); }
Opt O5_NamedOpt(bool c)  { Opt r; if (c) r.emplace(5); return r; }
Opt O6_NamedOptMixed(bool c) { Opt r; if (!c) return std::nullopt; r.emplace(6); return r; }
Opt O7_TwoPaths(bool c)  { if (!c) return std::nullopt; return Opt{std::in_place, 7}; }

Exp E1_TPrvalue()        { return Tracer{11}; }
Exp E2_InPlace(bool c)   { if (!c) return std::unexpected(Error::NotFound); return Exp{std::in_place, 12}; }
Exp E3_NamedExp(bool c)  { Exp r{std::in_place, 13}; if (!c) return std::unexpected(Error::NotFound); return r; }
Exp E4_NamedExpOnly(bool c) { Exp r{std::in_place, 14}; if (!c) r = std::unexpected(Error::NotFound); return r; }

#define RUN(f, ...) do { std::puts(#f ":"); auto r = f(__VA_ARGS__); (void)r; } while (0)
int main() {
    RUN(O1_TPrvalue); RUN(O2_TNamed); RUN(O3_InPlace); RUN(O4_MakeOptional);
    RUN(O5_NamedOpt, true); RUN(O6_NamedOptMixed, true); RUN(O7_TwoPaths, true);
    RUN(E1_TPrvalue); RUN(E2_InPlace, true); RUN(E3_NamedExp, true); RUN(E4_NamedExpOnly, true);
}
