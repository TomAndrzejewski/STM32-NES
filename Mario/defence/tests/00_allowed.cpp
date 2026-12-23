// DEFENCE: none, this image shows C++ features that are allowed and cost nothing at runtime
// WITHOUT IT: -
// CAUGHT BY: -
// EXPECT: BUILD_OK

#include <array>
#include <cstdint>
#include <expected>

namespace {

enum class ParseError : std::uint8_t {
    Empty,
    TooBig,
};

// Table computed by the compiler, placed in Flash
constexpr std::array<std::uint8_t, 8> MakeSquares()
{
    std::array<std::uint8_t, 8> table{};
    for (std::size_t i = 0; i < table.size(); i++) {
        table[i] = static_cast<std::uint8_t>(i * i);
    }
    return table;
}

constexpr auto SQUARES = MakeSquares();
static_assert(SQUARES[3] == 9);

// Global object with a constexpr constructor, initialized before reset ends
class Counter {
public:
    constexpr explicit Counter(int start) : m_value(start) {}
    void Increment() { m_value++; }
    int Get() const { return m_value; }

private:
    int m_value;
};

constinit Counter s_ticks{0};

// Error returned as a value, no exceptions involved
std::expected<int, ParseError> Parse(int raw)
{
    if (raw == 0) {
        return std::unexpected(ParseError::Empty);
    }
    if (raw > 100) {
        return std::unexpected(ParseError::TooBig);
    }
    return raw * 2;
}

template <typename T, std::size_t N>
T Sum(const std::array<T, N>& values)
{
    T sum{};
    for (const T& v : values) {
        sum += v;
    }
    return sum;
}

volatile int s_input = 7;
volatile int s_output = 0;

} // namespace

// Interrupt handler with C linkage, so the vector table finds it
extern "C" void SysTick_Handler(void)
{
    s_ticks.Increment();
}

int main()
{
    auto parsed = Parse(s_input);

    // Error checked explicitly: has_value(), operator* and value_or() never abort
    int result = parsed.has_value() ? *parsed : -1;
    result += Parse(0).value_or(0);

    s_output = result + Sum(SQUARES) + s_ticks.Get();

    while (true) {
    }
}
