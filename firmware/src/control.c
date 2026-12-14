#include "extensions.h"

/* CRC-16/CCITT-FALSE, init FFFF, unreflected, xorout 0. */
uint16_t crc16(const uint8_t *p, unsigned n) {
    uint16_t crc = 0xffffu;
    while (n--) {
        crc ^= (uint16_t)*p++ << 8;
        for (unsigned i = 0; i < 8; ++i)
            crc = (uint16_t)(((uint32_t)crc << 1) ^ ((crc & 0x8000u) ? 0x1021u : 0u));
    }
    return crc;
}

/* Discrete controller: 20 ms step, input and output 0..1000.
 * Differentiate the measurement to avoid a setpoint kick. */
uint16_t pid_step(Pid *s, uint16_t target, uint16_t speed) {
    int32_t e = (int32_t)target - speed;
    int32_t pd = 2 * e - 3 * ((int32_t)speed - s->previous);
    s->previous = speed;
    int32_t next = s->integral + e;
    int32_t trial = pd + next / 8;
    if (!((trial > 1000 && e > 0) || (trial < 0 && e < 0)))
        s->integral = next < 0 ? 0 : next > 8000 ? 8000 : next;
    int32_t output = pd + s->integral / 8;
    return (uint16_t)(output < 0 ? 0 : output > 1000 ? 1000 : output);
}
