// DEFENCE: no code before main()
// WITHOUT IT: constructor of a global object runs before main(), before clocks are enabled: writes to a peripheral are lost or end in a fault
// CAUGHT BY: symbol check
// EXPECT: FORBIDDEN SYMBOL: _GLOBAL__sub_I_

#include <cstdint>

class Led {
public:
    Led()
    {
        // GPIOA ODR: peripheral write in a constructor, impossible at compile time
        *reinterpret_cast<volatile std::uint32_t*>(0x40020014u) |= 1u;
    }
};

Led s_led;

int main()
{
    while (true) {
    }
}
