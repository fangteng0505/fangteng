#include "lab.h"
#include "signal_tools.h"
#ifndef VREF_MV
#define VREF_MV 3300u
#endif

int main(void) {
    board_init();
    serial_init();
    if (!adc_begin()) fault("ERR ADC init");
    serial_write("ms,raw,mv\r\n");
    uint16_t block[10];
    uint32_t last = 0;
    unsigned count = 0;
    bool high = false;
    for (;;) {
        uint32_t now = millis();
        if (!due(&last, now, 10)) continue;
        block[count++] = adc_or_stop();
        if (count != 10) continue;
        count = 0;
        uint16_t raw = trimmed_mean(block, 10);
        uint16_t mv = to_mv(raw, VREF_MV);
        high = schmitt(high, mv, 1400, 1800);
        led_set(high);
        serial_sample(now, raw, mv);
    }
}
