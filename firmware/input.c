#include "input.h"

// A bit is entered when its key is released, so that holding both keys can
// clear instead. Fast typing overlaps the keys (the second goes down before the
// first is up), so bits are always entered in the order the keys were pressed.

static bool down[2];           // indexed by bit: [0] is the "0" key, [1] the "1" key
static uint8_t pending[2];     // pressed but not entered yet, oldest first
static uint8_t pending_count;
static uint32_t both_since;    // when the second key went down
static bool cleared;           // this hold has already cleared

input_result_t input_update(int zero_edge, int one_edge, uint32_t now, uint32_t clear_hold_ms) {
    const int edges[2] = { zero_edge, one_edge };
    input_result_t result = { 0 };

    for (uint8_t bit = 0; bit < 2; bit++) {
        if (edges[bit] >= 0) continue;
        down[bit] = false;
        cleared = false;

        // Enter this key's bit, after any key that was pressed before it
        uint8_t n = 0;
        for (uint8_t i = 0; i < pending_count; i++)
            if (pending[i] == bit) n = i + 1;
        for (uint8_t i = 0; i < n; i++) result.bits[result.count++] = pending[i];
        if (n == 1) pending[0] = pending[1];
        pending_count -= n;
    }

    for (uint8_t bit = 0; bit < 2; bit++) {
        if (edges[bit] <= 0) continue;
        down[bit] = true;
        pending[pending_count++] = bit;
        both_since = now;
    }

    if (down[0] && down[1] && !cleared && now - both_since >= clear_hold_ms) {
        pending_count = 0;
        cleared = true;
        result.clear = true;
    }
    return result;
}

void input_discard(void) {
    pending_count = 0;
}
