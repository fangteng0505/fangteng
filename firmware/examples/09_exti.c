#include "extensions.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    serial_init();
    exti_start();
    uint32_t old = 0;
    for (;;) {
        uint32_t n = exti_edges();
        if (n == old) continue;
        old = n;
        led_set(n & 1u);
        serial_write("edges=");
        serial_number(n);
        serial_write("\r\n");
    }
}
