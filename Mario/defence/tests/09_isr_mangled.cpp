// DEFENCE: interrupt handlers keep their C names
// WITHOUT IT: compiles and links, but the vector table still points to Default_Handler: the first interrupt hangs the MCU in an endless loop
// CAUGHT BY: symbol check
// EXPECT: FORBIDDEN SYMBOL: SysTick_Handler\(\)

volatile int s_ticks = 0;

void SysTick_Handler(void)
{
    s_ticks = s_ticks + 1;
}

int main()
{
    while (true) {
    }
}
