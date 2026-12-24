// DEFENCE: no destructors of global objects
// WITHOUT IT: every such object is registered at startup to be destroyed at exit, which never happens on an MCU: wasted Flash, RAM and code before main()
// CAUGHT BY: symbol check
// EXPECT: FORBIDDEN SYMBOL: (__aeabi_atexit|atexit)

#include <cstdint>

class Logger {
public:
    constexpr Logger() = default;
    ~Logger()
    {
        // Peripheral write in a destructor
        *reinterpret_cast<volatile std::uint32_t*>(0x40020014u) = 0u;
    }
};

Logger s_logger;

int main()
{
    while (true) {
    }
}
