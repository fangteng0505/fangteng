#include <stdint.h>

extern uint32_t _stack, _data, _edata, _sidata, _bss, _ebss;
extern int main(void);
extern void SysTick_Handler(void);
extern void TIM2_IRQHandler(void);
extern void EXTI15_10_IRQHandler(void);
#ifdef LAB_RTOS
extern void vPortSVCHandler(void), xPortPendSVHandler(void), xPortSysTickHandler(void);
#endif

_Noreturn void Reset_Handler(void);
static _Noreturn void halt(void) {
    for (;;) __asm volatile("wfi");
}

_Noreturn void Reset_Handler(void) {
    *(volatile uint32_t *)0xe000ed08u = 0x08000000u; /* VTOR */
    __asm volatile("dsb\n isb" ::: "memory");
#ifdef __ARMCC_VERSION
    extern void __main(void);
    __main(); /* Arm Compiler scatter loading and C runtime entry */
#else
    uint32_t *src = &_sidata;
    for (uint32_t *p = &_data; p < &_edata; ++p) *p = *src++;
    for (uint32_t *p = &_bss; p < &_ebss; ++p) *p = 0;
    (void)main();
#endif
    halt();
}

/* Keep the vector table at the start of flash. */
typedef void (*Handler)(void);
__attribute__((section(".vectors"), used))
static const Handler vectors[16 + 128] = {
#ifdef __ARMCC_VERSION
    [0] = (Handler)0x20014000u,
#else
    [0] = (Handler)&_stack,
#endif
    [1] = Reset_Handler,
    [2] = halt, [3] = halt, [4] = halt, [5] = halt, [6] = halt,
    [12] = halt,
#ifdef LAB_RTOS
    [11] = vPortSVCHandler, [14] = xPortPendSVHandler, [15] = xPortSysTickHandler,
#else
    [11] = halt, [14] = halt,
    [15] = SysTick_Handler,
#endif
    [16 + 40] = EXTI15_10_IRQHandler,
    [16 + 28] = TIM2_IRQHandler
};
