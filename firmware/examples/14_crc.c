#include "extensions.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    serial_init();
    uint8_t line[64];
    unsigned n = 0;
    bool overflow = false;
    for (;;) {
        char ch;
        if (!serial_read(&ch) || ch == '\r') continue;
        if (ch != '\n') {
            if (n == sizeof line) overflow = true;
            else line[n++] = (uint8_t)ch;
            continue;
        }
        if (overflow) serial_write("ERR length");
        else {
            static const char hex[] = "0123456789ABCDEF";
            uint16_t crc = crc16(line, n);
            char out[5];
            for (int i = 3; i >= 0; --i) {
                out[i] = hex[crc & 15u];
                crc >>= 4;
            }
            out[4] = 0;
            serial_write(out);
        }
        serial_write("\r\n");
        n = 0;
        overflow = false;
    }
}
