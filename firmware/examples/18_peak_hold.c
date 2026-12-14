#include "extensions.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    serial_init();
    if (!adc_begin()) fault("ERR ADC init");
    Button b = {0};
    uint16_t peak = 0;
    uint32_t sample = 0, report = 0;
    for (;;) {
        uint32_t t = millis();
        if (pressed(&b, button_raw(), t)) peak = 0;
        if (due(&sample, t, 5)) {
            uint16_t raw = adc_or_stop();
            if (raw > peak) peak = raw;
        }
        if (due(&report, t, 100)) serial_sample(t, peak, to_mv(peak, VREF_MV));
    }
}
