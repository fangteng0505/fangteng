#include "lab.h"

int main(void) {
    board_init();
    serial_init();
    serial_write("LED: 1=on 0=off ?=read\r\n");
    bool on = false;
    for (;;) {
        char c;
        if (!serial_read(&c)) continue;
        if (c == '1' || c == '0') {
            on = c == '1';
            led_set(on);
        } else if (c != '?') {
            continue;
        }
        serial_write(on ? "LED=1\r\n" : "LED=0\r\n");
    }
}
