#include "extensions.h"
#include "signal_tools.h"
#include <stdio.h>

#define CHECK(expr) do { if (!(expr)) { \
    printf("FAIL line %d: %s\n", __LINE__, #expr); return 1; } ++checks; \
} while (0)

int main(void) {
    unsigned checks = 0;
    Button b = {0};
    CHECK(!pressed(&b, true, 1));
    CHECK(!pressed(&b, false, 5));
    CHECK(!pressed(&b, true, 8));
    CHECK(!pressed(&b, true, 32));
    CHECK(pressed(&b, true, 33));
    CHECK(!pressed(&b, true, 2000));
    CHECK(!pressed(&b, false, 2100));
    CHECK(!pressed(&b, false, 2125));
    CHECK(!pressed(&b, true, UINT32_MAX - 10));
    CHECK(pressed(&b, true, 14));

    uint32_t last = UINT32_MAX - 5;
    CHECK(!due(&last, 3, 10));
    CHECK(due(&last, 4, 10) && last == 4);
    CHECK(due(&last, 39, 10) && last == 34);
    CHECK(!due(&last, 40, 0));
    CHECK(triangle(0) == 0 && triangle(2000) == 0);
    CHECK(triangle(999) == 999 && triangle(1001) == 999);
    CHECK(triangle(1000) == 1000);

    uint16_t x[] = {0, 4095, 100, 200, 300};
    CHECK(trimmed_mean(x, 5) == 200);
    CHECK(trimmed_mean(x, 2) == 2048);
    CHECK(trimmed_mean(x + 1, 1) == 4095);
    CHECK(trimmed_mean(NULL, 0) == 0);
    CHECK(!schmitt(false, 1799, 1400, 1800));
    CHECK(schmitt(false, 1800, 1400, 1800));
    CHECK(schmitt(true, 1401, 1400, 1800));
    CHECK(!schmitt(true, 1400, 1400, 1800));
    CHECK(schmitt(true, 0, 1800, 1400));
    CHECK(to_mv(0, 3300) == 0 && to_mv(4095, 3300) == 3300);
    CHECK(to_mv(4096, 3300) == 3300);
    for (unsigned i = 1; i <= 4095; ++i) {
        CHECK(to_mv(i, 3300) >= to_mv(i - 1, 3300));
        CHECK(to_mv(i, 1000) <= 1000);
    }
    CHECK(crc16((const uint8_t *)"123456789", 9) == 0x29b1u);
    CHECK(crc16(NULL, 0) == 0xffffu);
    Pid loop = {0};
    int32_t q = 0;
    for (unsigned i = 0; i < 600; ++i) {
        uint16_t target = i < 300 ? 650 : 200;
        uint16_t u = pid_step(&loop, target, (uint16_t)((q + 128) / 256));
        CHECK(u <= 1000 && loop.integral >= 0 && loop.integral <= 8000);
        q += (u * 256 - q) / 10;
        if (i == 299 || i == 599) CHECK(q / 256 >= target - 2 && q / 256 <= target + 2);
    }
    printf("%u checks passed\n", checks);
    return 0;
}
