#include "signal_tools.h"

bool pressed(Button *b, bool level, uint32_t now) {
    if (level != b->candidate) {
        b->candidate = level;
        b->changed_at = now;
    }
    if (level == b->stable || now - b->changed_at < 25u) return false;
    b->stable = level;
    return level;
}

bool due(uint32_t *previous, uint32_t now, uint32_t period) {
    uint32_t elapsed = now - *previous;
    if (!period || elapsed < period) return false;
    /* Skip missed frames without accumulating drift or generating a burst. */
    *previous += elapsed - elapsed % period;
    return true;
}

uint16_t triangle(uint32_t phase_ms) {
    uint32_t x = phase_ms % 2000u;
    return (uint16_t)(x <= 1000u ? x : 2000u - x);
}

uint16_t to_mv(uint16_t raw, uint16_t reference_mv) {
    if (raw > 4095u) raw = 4095u;
    return (uint16_t)(((uint32_t)raw * reference_mv + 2047u) / 4095u);
}

/* Drop one minimum and one maximum. For 1 or 2 values use a plain mean. */
uint16_t trimmed_mean(const uint16_t *samples, uint16_t length) {
    if (!samples || !length) return 0;
    uint32_t sum = 0;
    uint16_t low = UINT16_MAX, high = 0;
    for (uint16_t i = 0; i < length; ++i) {
        uint16_t x = samples[i];
        if (x < low) low = x;
        if (x > high) high = x;
        sum += x;
    }
    if (length > 2u) {
        sum -= (uint32_t)low + high;
        length -= 2u;
    }
    return (uint16_t)((sum + length / 2u) / length);
}

bool schmitt(bool high, uint16_t mv, uint16_t low_mv, uint16_t high_mv) {
    if (low_mv >= high_mv) return high;
    return high ? mv > low_mv : mv >= high_mv;
}
