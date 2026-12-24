// DEFENCE: no heap hidden inside the standard library containers
// WITHOUT IT: std::vector grows on the heap, the code looks innocent and fails only under load
// CAUGHT BY: linker (allocation functions are wrapped and the wrappers do not exist)
// EXPECT: undefined reference to `__wrap_(malloc|free)'

#include <vector>

volatile int s_count = 3;
volatile int s_output = 0;

int main()
{
    std::vector<int> values;
    for (int i = 0; i < s_count; i++) {
        values.push_back(i);
    }
    s_output = static_cast<int>(values.size());

    while (true) {
    }
}
