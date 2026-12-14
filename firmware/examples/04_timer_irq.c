#include "lab.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    serial_init();
    timer_start_10hz();
    uint32_t last = 0;
    for (;;) {
        uint32_t n = timer_ticks();
        led_set((n / 5u) & 1u);
        if (due(&last, n, 10)) {
            serial_write("ticks=");
            serial_number(n);
            serial_write("\r\n");
        }
    }
}
