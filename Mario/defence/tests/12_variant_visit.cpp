// DEFENCE: paths to abort are judged on optimized code only
// WITHOUT IT: without optimization std::visit keeps an unreachable "throw" branch, a correct program would fail the Debug build
// CAUGHT BY: - (must build: the twin image with Release flags proves the branch is dead)
// EXPECT: BUILD_OK

#include <variant>

namespace {

struct Walking {
    int speed;
};

struct Jumping {
    int height;
};

std::variant<Walking, Jumping> s_state{Walking{2}};
volatile int s_output = 0;

} // namespace

int main()
{
    s_output = std::visit(
        [](const auto& state) {
            if constexpr (requires { state.speed; }) {
                return state.speed;
            } else {
                return state.height;
            }
        },
        s_state);

    while (true) {
    }
}
