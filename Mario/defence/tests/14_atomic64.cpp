// DEFENCE: no 64-bit atomics
// WITHOUT IT: Cortex-M4 has no 64-bit atomic instructions, a library fallback would need locks the MCU does not have
// CAUGHT BY: linker (the 64-bit atomic helpers are not provided)
// EXPECT: undefined reference to `__atomic_[a-z_]+_8'

#include <atomic>
#include <cstdint>

std::atomic<std::uint64_t> s_ticks{0};

int main()
{
    s_ticks.fetch_add(1);

    while (true) {
    }
}
