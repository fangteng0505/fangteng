#include "extensions.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    serial_init();
    pwm_start();
    uint16_t value = 0;
    bool bad = false, seen = false;
    for (;;) {
        char c;
        if (!serial_read(&c) || c == '\r') continue;
        if (c == '\n') {
            if (!bad && seen) {
                pwm_write(value);
                serial_write("permille=");
                serial_number(value);
                serial_write("\r\n");
            } else serial_write("ERR 0..1000\r\n");
            bad = seen = false;
            value = 0;
        } else if (!bad && c >= '0' && c <= '9') {
            seen = true;
            value = 10u * value + (unsigned)(c - '0');
            bad = value > 1000;
        } else bad = true;
    }
}
