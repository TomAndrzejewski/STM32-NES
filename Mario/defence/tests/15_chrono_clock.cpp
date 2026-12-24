// DEFENCE: no standard clocks
// WITHOUT IT: steady_clock::now() links against a stub that always fails, the game silently gets a meaningless time
// CAUGHT BY: symbol check (the clock and the gettimeofday stub)
// EXPECT: FORBIDDEN SYMBOL: .*(steady_clock::now|_gettimeofday)

#include <chrono>

volatile long long s_now;

int main()
{
    s_now = std::chrono::steady_clock::now().time_since_epoch().count();

    while (true) {
    }
}
