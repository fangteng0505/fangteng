#include "lab.h"
#include "signal_tools.h"

int main(void) {
    board_init();
    Button key = {0};
    bool on = false;
    for (;;) {
        if (pressed(&key, button_raw(), millis())) {
            on = !on;
            led_set(on);
        }
    }
}
