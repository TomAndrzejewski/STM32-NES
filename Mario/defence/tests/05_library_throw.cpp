// DEFENCE: no exceptions pulled in by the standard library
// WITHOUT IT: at() out of range calls a library function compiled with exceptions, Flash grows and the MCU ends in terminate
// CAUGHT BY: symbol check (or linker, when the thrown exception needs the heap)
// EXPECT: (FORBIDDEN SYMBOL: std::__throw_out_of_range_fmt|undefined reference to `__wrap_malloc')

#include <array>

std::array<int, 4> s_values{1, 2, 3, 4};
volatile unsigned s_index = 7;
volatile int s_output = 0;

int main()
{
    s_output = s_values.at(s_index);

    while (true) {
    }
}
