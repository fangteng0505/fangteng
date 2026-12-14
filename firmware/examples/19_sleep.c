#include "extensions.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    serial_init();
    exti_start();
    bool on = false;
    uint32_t count = 0;
    for (;;) {
        sleep_until_edge();
        on = !on;
        led_set(on);
        serial_write("wake=");
        serial_number(++count);
        serial_write("\r\n");
        uint32_t t = millis();
        while (millis() - t < 80u) {}
    }
}
