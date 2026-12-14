#include <stdint.h>

extern uint32_t _stack, _data, _edata, _sidata, _bss, _ebss;
extern int main(void);
extern void SysTick_Handler(void);
extern void TIM2_IRQHandler(void);

static void halt(void) {
    for (;;) __asm volatile("wfi");
}

void Reset_Handler(void) {
    uint32_t *src = &_sidata;
    for (uint32_t *p = &_data; p < &_edata; ++p) *p = *src++;
    for (uint32_t *p = &_bss; p < &_ebss; ++p) *p = 0;
    (void)main();
    halt();
}

/* Only SysTick and TIM2 are enabled by the examples. */
typedef void (*Handler)(void);
__attribute__((section(".vectors"), used))
const Handler vectors[16 + 128] = {
    [0] = (Handler)&_stack,
    [1] = Reset_Handler,
    [2] = halt, [3] = halt, [4] = halt, [5] = halt, [6] = halt,
    [11] = halt, [12] = halt, [14] = halt,
    [15] = SysTick_Handler,
    [16 + 28] = TIM2_IRQHandler
};
