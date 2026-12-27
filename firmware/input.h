// Turns key presses and releases into bits and the "hold both to clear" gesture.
// No hardware access, so test/input_test.c can check it on a PC.
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t bits[2];  // bits entered, oldest first
    uint8_t count;    // how many of them are valid
    bool clear;       // both keys were held long enough to clear
} input_result_t;

// Call every loop. Edges are +1 for a press, -1 for a release, 0 for no change.
input_result_t input_update(int zero_edge, int one_edge, uint32_t now, uint32_t clear_hold_ms);

// Forget keys that are down now: releasing them enters nothing.
void input_discard(void);
