// DEFENCE: no exceptions in project code
// WITHOUT IT: unwinder and exception tables cost tens of KB of Flash, throw allocates on the heap
// CAUGHT BY: compiler (-fno-exceptions)
// EXPECT: exception handling disabled

volatile int s_input = 0;

int Check(int value)
{
    if (value == 0) {
        throw 1;
    }
    return value;
}

int main()
{
    Check(s_input);

    while (true) {
    }
}
