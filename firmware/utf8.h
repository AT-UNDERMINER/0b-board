// Reads one character from a UTF-8 string and moves past it. Invalid bytes give '?'.
#pragma once

#include <stdint.h>

static inline uint32_t utf8_next(const char **s) {
    const uint8_t *p = (const uint8_t *)*s;
    int extra = p[0] < 0x80 ? 0 : (p[0] & 0xE0) == 0xC0 ? 1 : (p[0] & 0xF0) == 0xE0 ? 2
              : (p[0] & 0xF8) == 0xF0 ? 3 : -1;
    if (extra <= 0) {
        *s += 1;
        return extra == 0 ? p[0] : '?';
    }
    uint32_t c = p[0] & (0x3F >> extra);
    for (int i = 1; i <= extra; i++) {
        if ((p[i] & 0xC0) != 0x80) {
            *s += i;
            return '?';
        }
        c = c << 6 | (p[i] & 0x3F);
    }
    *s += extra + 1;
    return c;
}
