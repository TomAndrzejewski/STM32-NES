struct Plain { int a; int b; };
constinit Plain g1{.a = 1, .b = 2};

struct Direct { int a; int b; Direct(const Direct&) = delete; };
constinit Direct g2{.a = 1, .b = 2};      // aggregate lost?

struct NonCopyable {
    constexpr NonCopyable() = default;
    NonCopyable(const NonCopyable&) = delete;
    NonCopyable& operator=(const NonCopyable&) = delete;
};
struct ViaBase : NonCopyable { int a; int b; };
constinit ViaBase g3{.a = 1, .b = 2};
void Bad() { auto copy = g3; (void)copy; }
