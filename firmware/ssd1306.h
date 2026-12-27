// Minimal SSD1306 driver for a 128x32 I2C OLED, drawing into a RAM framebuffer.
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "hardware/i2c.h"

#define OLED_WIDTH  128
#define OLED_HEIGHT 32

void ssd1306_init(i2c_inst_t *i2c, uint8_t addr);
void ssd1306_clear(void);
// Draws UTF-8 text with the 5x7 font scaled by `scale` (1 = 6 px per character).
// Accents use up to 3 rows above and 2 below the letter.
void ssd1306_text(int x, int y, const char *s, int scale);
void ssd1306_text_centered(int y, const char *s, int scale);
int ssd1306_text_width(const char *s, int scale);
void ssd1306_show(void);  // send the framebuffer to the display
void ssd1306_contrast(uint8_t level);
void ssd1306_power(bool on);
