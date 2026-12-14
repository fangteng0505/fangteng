#include "extensions.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    serial_init();
    keys_init();
    Button keys[4] = {0};
    unsigned page = 0;
    uint16_t values[] = {30, 50, 70};
    for (;;) {
        uint8_t state = keys_raw();
        for (unsigned i = 0; i < 4; ++i) {
            if (!pressed(&keys[i], (state >> i) & 1u, millis())) continue;
            if (i == 0) page = (page + 1) % 3;
            if (i == 1 && values[page] < 100) ++values[page];
            if (i == 2 && values[page] > 0) --values[page];
            if (i == 3) values[page] = 30 + 20 * page;
            led_set(values[page] >= 50);
            serial_write("page=");
            serial_number(page + 1);
            serial_write(" value=");
            serial_number(values[page]);
            serial_write("\r\n");
        }
    }
}
