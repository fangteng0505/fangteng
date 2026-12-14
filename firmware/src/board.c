/* STM32G474RE only. HSI16, no PLL, AHB/APB divisors = 1 (reset state).
 * Register offsets follow ST RM0440. No vendor code or runtime is needed. */
#include "lab.h"
#define REG(base, offset) (*(volatile uint32_t *)((base) + (offset)))
#define BIT(n) (1u << (n))
#define GPIO_A 0x48000000u
#define GPIO_C 0x48000800u
#define UART   0x40004400u
#define TIMER  0x40000000u
#define ADC    0x50000000u
#define AHB2EN REG(0x40021000u, 0x4cu)
#define APB1EN REG(0x40021000u, 0x58u)
#define STATUS REG(UART, 0x1cu)
#define ADC_CR1 REG(ADC, 0x08u)
#define ADC_FLAGS REG(ADC, 0x00u)

static volatile uint32_t ms, ticks;
void SysTick_Handler(void) { ++ms; }
uint32_t millis(void) { return ms; }

static void mode_a(unsigned pin, unsigned mode) {
    unsigned shift = 2u * pin;
    REG(GPIO_A, 0) = (REG(GPIO_A, 0) & ~(3u << shift)) | (mode << shift);
}

void board_init(void) {
    AHB2EN |= BIT(0) | BIT(2);
    (void)AHB2EN;
    led_set(false);
    mode_a(5, 1); /* LD2 */
    REG(GPIO_C, 0) &= ~(3u << 26);
    REG(GPIO_C, 0x0c) = (REG(GPIO_C, 0x0c) & ~(3u << 26)) | (2u << 26);
    /* Disable the UCPD dead-battery pull-downs for GPIO use. */
    APB1EN |= BIT(28);
    (void)APB1EN;
    REG(0x40007000u, 0x08) |= BIT(14);
#ifndef LAB_RTOS
    REG(0xe000e010u, 4) = 16000u - 1u;  /* SysTick reload */
    REG(0xe000e010u, 8) = 0;
    REG(0xe000e010u, 0) = 7;            /* core clock, IRQ, enable */
#endif
}

void led_set(bool on) { REG(GPIO_A, 0x18) = on ? BIT(5) : BIT(21); }
bool button_raw(void) { return (REG(GPIO_C, 0x10) & BIT(13)) != 0; }

void serial_init(void) {
    APB1EN |= BIT(17);
    (void)APB1EN;
    REG(GPIO_A, 0x20) = (REG(GPIO_A, 0x20) & ~0xff00u) | 0x7700u;
    mode_a(2, 2);
    mode_a(3, 2);
    REG(UART, 0x0c) = 139u; /* round(16 MHz / 115200), oversample x16 */
    REG(UART, 0) = BIT(3) | BIT(2) | BIT(0);
}

bool serial_read(char *out) {
    if (STATUS & 15u) REG(UART, 0x20) = 15u; /* clear PE/FE/NE/ORE */
    if (!(STATUS & BIT(5))) return false;
    *out = (char)REG(UART, 0x24);
    return true;
}

static void put_byte(char byte) {
    uint32_t start = millis();
    while (!(STATUS & BIT(7))) {
        if (millis() - start >= 5u) return;
    }
    REG(UART, 0x28) = (uint8_t)byte;
}

void serial_write(const char *s) {
    while (*s) put_byte(*s++);
}

void serial_number(uint32_t value) {
    char digits[10];
    unsigned n = 0;
    do {
        digits[n++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value);
    while (n) put_byte(digits[--n]);
}

void serial_sample(uint32_t time, uint16_t raw, uint16_t mv) {
    serial_number(time);
    put_byte(',');
    serial_number(raw);
    put_byte(',');
    serial_number(mv);
    serial_write("\r\n");
}

static void timer_base(uint32_t divisor, uint32_t steps) {
    APB1EN |= BIT(0);
    (void)APB1EN;
    REG(TIMER, 0x28) = divisor - 1u;
    REG(TIMER, 0x2c) = steps - 1u;
    REG(TIMER, 0x14) = 1; /* load PSC/ARR via UG */
    uint32_t start = millis();
    while (!(REG(TIMER, 0x10) & 1u)) {
        if (millis() - start >= 10u) {
            serial_init();
            fault("ERR TIM2 init");
        }
    }
    REG(TIMER, 0x10) = 0;
}

void timer_start_10hz(void) {
    timer_base(1600, 1000);
    REG(TIMER, 0x0c) = 1;
    REG(0xe000e100u, 0) = BIT(28); /* NVIC ISER0, TIM2 */
    REG(TIMER, 0) = 1;
}

void TIM2_IRQHandler(void) {
    REG(TIMER, 0x10) = 0;
    ++ticks;
}
uint32_t timer_ticks(void) { return ticks; }

void pwm_start(void) {
    timer_base(16, 1000);
    REG(GPIO_A, 0x20) = (REG(GPIO_A, 0x20) & ~(15u << 20)) | BIT(20);
    mode_a(5, 2); /* PA5 AF1 TIM2_CH1 */
    REG(TIMER, 0x18) = (6u << 4) | BIT(3); /* PWM1, preload */
    REG(TIMER, 0x20) = 1;
    REG(TIMER, 0) = 1;
}

void pwm_write(uint16_t permille) {
    REG(TIMER, 0x34) = permille > 1000u ? 1000u : permille;
}

static bool wait_bit(volatile uint32_t *reg, uint32_t bit, bool set) {
    uint32_t start = millis();
    while (((*reg & bit) != 0) != set)
        if (millis() - start >= 10u) return false;
    return true;
}

static void settle(void) {
    uint32_t start = millis();
    while (millis() - start < 2u) {}
}

bool adc_begin(void) {
    mode_a(0, 3);
    AHB2EN |= BIT(13);
    (void)AHB2EN;
    REG(ADC, 0x308) = 3u << 16; /* synchronous HCLK / 4 */
    ADC_CR1 = 0;                 /* leave deep power-down */
    ADC_CR1 = BIT(28);           /* ADVREGEN */
    settle();
    ADC_CR1 |= BIT(31);          /* single-ended calibration */
    if (!wait_bit(&ADC_CR1, BIT(31), false)) return false;
    settle();
    REG(ADC, 0x14) = 6u << 3;  /* CH1, 247.5 cycles */
    REG(ADC, 0x30) = BIT(6);   /* one conversion, rank 1 = channel 1 */
    ADC_FLAGS = 1;
    ADC_CR1 |= 1;
    return wait_bit(&ADC_FLAGS, 1, true);
}

bool adc_read(uint16_t *out) {
    ADC_CR1 |= BIT(2);
    if (!wait_bit(&ADC_FLAGS, BIT(2), true)) return false;
    *out = (uint16_t)REG(ADC, 0x40);
    return true;
}

_Noreturn void fault(const char *message) {
    serial_write(message);
    serial_write("\r\n");
    for (;;) led_set((millis() / 100u) & 1u);
}

uint16_t adc_or_stop(void) {
    uint16_t raw = 0;
    if (!adc_read(&raw)) fault("ERR ADC timeout");
    return raw;
}
