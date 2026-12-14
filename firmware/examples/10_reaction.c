#include "extensions.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    serial_init();
    Button b = {0};
    uint32_t start = 0, wait = 1500, seed = 17;
    bool lit = false;
    serial_write("Wait for LED, then press B1\r\n");
    for (;;) {
        uint32_t t = millis();
        if (!lit && t - start >= wait) {
            lit = true;
            start = t;
            led_set(true);
        }
        if (pressed(&b, button_raw(), t)) {
            if (lit && b.changed_at - start <= t - start) {
                serial_write("reaction_ms=");
                serial_number(b.changed_at - start);
                serial_write("\r\n");
            } else serial_write("early\r\n");
            led_set(false);
            lit = false;
            seed = (seed ^ t) * 1664525u + 1013904223u;
            wait = 1000u + seed % 3000u;
            start = t;
        }
    }
}
