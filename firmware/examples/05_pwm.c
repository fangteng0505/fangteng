#include "lab.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    pwm_start();
    uint32_t last = 0;
    for (;;) {
        uint32_t now = millis();
        if (due(&last, now, 5)) pwm_write(triangle(now));
    }
}
