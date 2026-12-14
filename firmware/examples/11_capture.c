#include "extensions.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    serial_init();
    capture_start();
    uint32_t period, report = 0;
    for (;;) {
        if (capture_period(&period) && due(&report, millis(), 200)) {
            serial_write("period_us=");
            serial_number(period);
            serial_write(" Hz=");
            serial_number(1000000u / period);
            serial_write("\r\n");
        }
    }
}
