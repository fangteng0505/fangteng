#include "extensions.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    serial_init();
    static volatile uint16_t frame[8] __attribute__((aligned(4)));
    if (!scan_begin()) fault("ERR ADC init");
    serial_write("ms,pa0,pa1,pb0,pb1,pc0,pc1,pc2,pc3\r\n");
    uint32_t last = 0;
    for (;;) {
        uint32_t now = millis();
        if (!due(&last, now, 100)) continue;
        if (!scan_read(frame)) fault("ERR DMA");
        serial_number(now);
        for (unsigned i = 0; i < 8; ++i) {
            serial_write(",");
            serial_number(to_mv(frame[i], VREF_MV));
        }
        serial_write("\r\n");
    }
}
