#include "extensions.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    serial_init();
    Pid s = {0};
    int32_t speed_q8 = 0;
    uint16_t target = 650;
    uint32_t last = 0;
    serial_write("ms,target,speed,drive\r\n");
    for (;;) {
        char c;
        if (serial_read(&c) && c >= '0' && c <= '9')
            target = 100u * (unsigned)(c - '0');
        uint32_t now = millis();
        if (!due(&last, now, 20)) continue;
        uint16_t speed = (uint16_t)((speed_q8 + 128) / 256);
        uint16_t drive = pid_step(&s, target, speed);
        speed_q8 += ((int32_t)drive * 256 - speed_q8) / 10;
        serial_number(now);
        serial_write(",");
        serial_number(target);
        serial_write(",");
        serial_number(speed);
        serial_write(",");
        serial_number(drive);
        serial_write("\r\n");
    }
}
