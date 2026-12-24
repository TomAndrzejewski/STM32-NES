// DEFENCE: no heap, operator new is not available
// WITHOUT IT: the heap grows towards the stack, they collide at a random moment of the game
// CAUGHT BY: linker (allocation functions are wrapped and the wrappers do not exist)
// EXPECT: undefined reference to `__wrap_malloc'

volatile int* volatile s_value = nullptr;

int main()
{
    s_value = new int(42);

    while (true) {
    }
}
