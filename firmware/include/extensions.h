#ifndef EXTENSIONS_H
#define EXTENSIONS_H
#include "lab.h"

#ifndef VREF_MV
#define VREF_MV 3300u
#endif
void exti_start(void);
uint32_t exti_edges(void);
void sleep_until_edge(void);
void capture_start(void);
bool capture_period(uint32_t *period_us);
bool scan_begin(void);
bool scan_read(volatile uint16_t frame[8]);
bool oled_begin(void);
bool oled_meter(uint16_t permille);
void keys_init(void);
uint8_t keys_raw(void);
uint16_t crc16(const uint8_t *p, unsigned n);
typedef struct { int32_t integral, previous; } Pid;
uint16_t pid_step(Pid *s, uint16_t target, uint16_t speed);
#endif
