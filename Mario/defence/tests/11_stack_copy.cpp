// DEFENCE: no hidden big copies on the stack
// WITHOUT IT: passing a big struct by value copies it on a 1 KB stack, the overflow silently corrupts RAM below the stack
// CAUGHT BY: compiler (stack frame limit of a single function)
// EXPECT: stack usage is [0-9]+ bytes

#include <cstdint>

struct Level {
    std::uint8_t tiles[600];
};

constinit Level s_level{};
volatile int s_output = 0;

[[gnu::noinline]] int CountSolid(Level level)
{
    int count = 0;
    for (std::uint8_t tile : level.tiles) {
        count += (tile != 0) ? 1 : 0;
    }
    return count;
}

int main()
{
    s_output = CountSolid(s_level);

    while (true) {
    }
}
