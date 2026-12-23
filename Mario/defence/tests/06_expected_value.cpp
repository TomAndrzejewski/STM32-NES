// DEFENCE: no abort()
// WITHOUT IT: std::expected::value() on an error calls abort() instead of throwing, the MCU silently hangs in _exit
// CAUGHT BY: symbol check
// EXPECT: FORBIDDEN SYMBOL: abort

#include <expected>

volatile int s_input = 0;
volatile int s_output = 0;

std::expected<int, int> Parse(int raw)
{
    if (raw == 0) {
        return std::unexpected(-1);
    }
    return raw;
}

int main()
{
    s_output = Parse(s_input).value();

    while (true) {
    }
}
