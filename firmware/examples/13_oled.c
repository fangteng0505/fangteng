#include "extensions.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    serial_init();
    if (!adc_begin()) fault("ERR ADC init");
    if (!oled_begin()) fault("ERR SSD1306");
    uint32_t last = 0;
    for (;;) {
        uint32_t t = millis();
        if (!due(&last, t, 200)) continue;
        uint16_t raw = adc_or_stop();
        if (!oled_meter(to_mv(raw, 1000))) fault("ERR I2C");
        serial_sample(t, raw, to_mv(raw, VREF_MV));
    }
}
