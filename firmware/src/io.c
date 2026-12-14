#include "extensions.h"

#define MMIO(a) (*(volatile uint32_t *)(a))
#define RCC 0x40021000u
#define PA 0x48000000u
#define PB 0x48000400u
#define PC 0x48000800u
#define EXTI 0x40010400u
#define T2 0x40000000u
#define ADC 0x50000000u
#define DMA 0x40020000u
#define LINE (1u << 13)

static volatile uint32_t edges;

void exti_start(void) {
    MMIO(RCC + 0x60) |= 1u;  /* SYSCFG */
    (void)MMIO(RCC + 0x60);
    MMIO(0x40010014u) = (MMIO(0x40010014u) & ~0xf0u) | 0x20u; /* PC13 */
    MMIO(EXTI + 8) |= LINE;
    MMIO(EXTI + 0x14) = LINE;
    MMIO(EXTI) |= LINE;
    MMIO(0xe000e104u) = 1u << 8; /* EXTI15_10, IRQ 40 */
}

void EXTI15_10_IRQHandler(void) {
    if (MMIO(EXTI + 0x14) & LINE) {
        MMIO(EXTI + 0x14) = LINE;
        ++edges;
    }
}
uint32_t exti_edges(void) { return edges; }

void sleep_until_edge(void) {
    /* Main thread only. Pause SysTick, keep normal Sleep (not STOP). */
    uint32_t before = edges;
    MMIO(0xe000e010u) = 0;
    __asm volatile("cpsid i" ::: "memory");
    while (before == edges) {
        __asm volatile("dsb\n wfi\n cpsie i\n isb\n cpsid i" ::: "memory");
    }
    MMIO(0xe000e010u) = 7;
    __asm volatile("cpsie i" ::: "memory");
}

void capture_start(void) {
    MMIO(RCC + 0x58) |= 1u;
    (void)MMIO(RCC + 0x58);
    MMIO(PA + 0x20) = (MMIO(PA + 0x20) & ~15u) | 1u;
    MMIO(PA) = (MMIO(PA) & ~3u) | 2u;  /* PA0 AF1 */
    MMIO(T2 + 0x28) = 15u;
    MMIO(T2 + 0x2c) = 0xffffffffu;
    MMIO(T2 + 0x14) = 1u;
    MMIO(T2 + 0x18) = 1u;  /* CC1S = TI1 */
    MMIO(T2 + 0x10) = 0;
    MMIO(T2 + 0x20) = 1u;
    MMIO(T2) = 1u;
}

bool capture_period(uint32_t *period_us) {
    static uint32_t previous;
    static bool primed;
    uint32_t flags = MMIO(T2 + 0x10);
    if (!(flags & 2u)) return false;
    uint32_t stamp = MMIO(T2 + 0x34); /* clears CC1IF */
    if (flags & (1u << 9)) {
        MMIO(T2 + 0x10) = ~(1u << 9);
        primed = false;
    }
    *period_us = stamp - previous;
    previous = stamp;
    bool valid = primed && *period_us;
    primed = true;
    return valid;
}

bool scan_begin(void) {
    MMIO(RCC + 0x4c) |= 7u;
    MMIO(RCC + 0x48) |= 5u; /* DMA1 + DMAMUX1 */
    (void)MMIO(RCC + 0x48);
    MMIO(PA) |= 15u;
    MMIO(PB) |= 15u;
    MMIO(PC) |= 255u;
    if (!adc_begin()) return false;
    /* Eight ranks: PA0 PA1 PB0 PB1 PC0 PC1 PC2 PC3, 247.5 cycles. */
    MMIO(ADC + 0x14) = (6u<<3) | (6u<<6) | (6u<<18) | (6u<<21) | (6u<<24) | (6u<<27);
    MMIO(ADC + 0x18) = (6u<<15) | (6u<<6);
    MMIO(ADC + 0x30) = 7u | (1u<<6) | (2u<<12) | (15u<<18) | (12u<<24);
    MMIO(ADC + 0x34) = 6u | (7u<<6) | (8u<<12) | (9u<<18);
    MMIO(ADC + 0x0c) |= 3u; /* keep issuing requests across software starts */
    MMIO(0x40020800u) = 5u; /* DMAMUX channel 0: ADC1 */
    MMIO(DMA + 0x10) = ADC + 0x40;
    return true;
}

bool scan_read(volatile uint16_t frame[8]) {
    /* Normal mode: stop after one complete scan, never expose a partial frame. */
    MMIO(DMA + 8) = 0;
    MMIO(DMA + 4) = 15u;
    MMIO(DMA + 0x14) = (uintptr_t)frame;
    MMIO(DMA + 0x0c) = 8u;
    MMIO(DMA + 8) = (1u<<10) | (1u<<8) | (1u<<7) | 1u;
    MMIO(ADC + 8) |= 4u;
    uint32_t start = millis();
    while (!(MMIO(DMA) & 10u) && millis() - start < 10u) {}
    MMIO(DMA + 8) = 0;
    __asm volatile("dmb" ::: "memory");
    return (MMIO(DMA) & 10u) == 2u && !(MMIO(ADC) & 16u) && !MMIO(DMA + 0x0c);
}

void keys_init(void) {
    MMIO(RCC + 0x4c) |= 2u;
    (void)MMIO(RCC + 0x4c);
    MMIO(PB) &= ~0xff00u; /* PB4..7 */
    MMIO(PB + 0x0c) = (MMIO(PB + 0x0c) & ~0xff00u) | 0x5500u;
}
uint8_t keys_raw(void) { return (uint8_t)((~MMIO(PB + 0x10) >> 4) & 15u); }
