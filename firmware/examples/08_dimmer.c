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
    pwm_start();
    Button key = {0};
    bool hold = false;
    uint32_t last = 0;
    for (;;) {
        uint32_t now = millis();
        if (pressed(&key, button_raw(), now)) hold = !hold;
        if (!due(&last, now, 50)) continue;
        uint16_t raw = adc_or_stop();
        if (!hold) pwm_write(to_mv(raw, 1000));
        serial_sample(now, raw, to_mv(raw, VREF_MV));
    }
}
