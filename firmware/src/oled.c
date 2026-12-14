/* SSD1306, 128 x 64, page addressing. Single-master open-drain bus.
 * PB8 SCL, PB9 SDA. External pull-ups to 3.3 V required. */
#include "extensions.h"
#define REG(a) (*(volatile uint32_t *)(a))
#define PB 0x48000400u
#define SCL 256u
#define SDA 512u
#define LINE(mask, high) (REG(PB + 0x18) = (high) ? (mask) : (mask) << 16)
static void delay_bus(void) {
    for (volatile unsigned i = 0; i < 18; ++i) __asm volatile("nop");
}
static bool clock_high(void) {
    LINE(SCL, true);
    uint32_t t = millis();
    while (!(REG(PB + 0x10) & SCL))
        if (millis() - t >= 2u) return false;
    delay_bus();
    return true;
}

static bool send(uint8_t byte) {
    for (unsigned i = 0; i < 8; ++i) {
        LINE(SDA, byte & 128u);
        delay_bus();
        if (!clock_high()) return false;
        LINE(SCL, false);
        byte <<= 1;
    }
    LINE(SDA, true);
    delay_bus();
    if (!clock_high()) return false;
    bool ack = !(REG(PB + 0x10) & SDA);
    LINE(SCL, false);
    return ack;
}

static bool transfer(uint8_t control, const uint8_t *bytes, unsigned count) {
    LINE(SDA, true);
    if (!clock_high() || !(REG(PB + 0x10) & SDA)) return false;
    LINE(SDA, false);
    delay_bus();
    LINE(SCL, false);
    bool ok = send(0x3c << 1) && send(control);
    for (unsigned i = 0; ok && i < count; ++i) ok = send(bytes[i]);
    LINE(SCL, false);
    LINE(SDA, false);
    delay_bus();
    bool stopped = clock_high();
    LINE(SDA, true);
    delay_bus();
    return ok && stopped;
}

static bool page(unsigned p, const uint8_t *data) {
    uint8_t seek[] = {(uint8_t)(0xb0u | p), 0, 0x10};
    return transfer(0, seek, 3) && transfer(0x40, data, 128);
}

bool oled_begin(void) {
    REG(0x4002104cu) |= 2u;
    (void)REG(0x4002104cu);
    REG(PB + 4) |= SCL | SDA;
    LINE(SCL | SDA, true);
    REG(PB) = (REG(PB) & ~0xf0000u) | 0x50000u;
    uint32_t t = millis();
    while (millis() - t < 100u) {}
    static const uint8_t init[] = {
        0xae,0xd5,0x80,0xa8,63,0xd3,0,0x40,0x8d,0x14,0x20,2,
        0xa1,0xc8,0xda,0x12,0x81,0x80,0xd9,0xf1,0xdb,0x40,0xa4,0xa6
    };
    static const uint8_t empty[128] = {0};
    static const uint8_t on = 0xaf;
    if (!transfer(0, init, sizeof init)) return false;
    for (unsigned i = 0; i < 8; ++i)
        if (!page(i, empty)) return false;
    return transfer(0, &on, 1);
}

bool oled_meter(uint16_t permille) {
    uint8_t pixels[128];
    unsigned width = (permille * 126u + 500u) / 1000u;
    for (unsigned i = 0; i < 128; ++i)
        pixels[i] = (i == 0 || i == 127 || i <= width) ? 0xff : 0x81;
    return page(3, pixels);
}
