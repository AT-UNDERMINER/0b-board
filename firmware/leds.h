// The two SK6812MINI-E key LEDs. Colours are 0xRRGGBB.
#pragma once

#include <stdint.h>
#include "pico/types.h"

#define LED_KEY_ONE  0  // first in the chain
#define LED_KEY_ZERO 1

void leds_init(uint pin);
void leds_set(uint32_t key_one, uint32_t key_zero);
// Show colours for `ms`, then turn off (in leds_task).
void leds_flash(uint32_t key_one, uint32_t key_zero, uint32_t ms);
void leds_task(void);
