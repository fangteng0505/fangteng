#ifndef SIGNAL_TOOLS_H
#define SIGNAL_TOOLS_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t changed_at;
    bool candidate;
    bool stable;
} Button;

/* All time intervals are in ms. Zero-initialize each state before first use. */
bool pressed(Button *button, bool level, uint32_t now);
bool due(uint32_t *previous, uint32_t now, uint32_t period);
uint16_t triangle(uint32_t phase_ms);
uint16_t to_mv(uint16_t raw, uint16_t reference_mv);
uint16_t trimmed_mean(const uint16_t *samples, uint16_t length);
bool schmitt(bool high, uint16_t mv, uint16_t low_mv, uint16_t high_mv);
#endif
