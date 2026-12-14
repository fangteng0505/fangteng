#include "lab.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    uint32_t last = 0;
    bool on = false;
    for (;;) {
        if (due(&last, millis(), 500)) {
            on = !on;
            led_set(on);
        }
    }
}
