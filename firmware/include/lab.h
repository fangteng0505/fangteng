#ifndef LAB_H
#define LAB_H
#include <stdbool.h>
#include <stdint.h>

/* Every example owns main(). Start with board_init() after a hardware reset. */
void board_init(void);
uint32_t millis(void);
void led_set(bool on);
bool button_raw(void);
void serial_init(void);
bool serial_read(char *out);
void serial_write(const char *s);
void serial_number(uint32_t value);
void serial_sample(uint32_t ms, uint16_t raw, uint16_t mv);

/* TIM2 is shared. Select interrupt OR PWM mode, once per reset. */
void timer_start_10hz(void);
uint32_t timer_ticks(void);
void pwm_start(void);
void pwm_write(uint16_t permille);

bool adc_begin(void);
bool adc_read(uint16_t *out);
uint16_t adc_or_stop(void);
void TIM2_IRQHandler(void);
void SysTick_Handler(void);
void EXTI15_10_IRQHandler(void);
_Noreturn void fault(const char *message);

#endif
