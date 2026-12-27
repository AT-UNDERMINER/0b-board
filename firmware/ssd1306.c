#include "ssd1306.h"

#include <string.h>
#include "accents.h"
#include "font.h"
#include "utf8.h"

#define I2C_TIMEOUT_US 50000  // the keyboard keeps working if the OLED is missing

static i2c_inst_t *oled_i2c;
static uint8_t oled_addr;

// Byte 0 is the I2C "data follows" control byte, then one byte per 8 vertical
// pixels: buf[1 + page * 128 + x], bit (y % 8)
static uint8_t buf[1 + OLED_WIDTH * OLED_HEIGHT / 8];

static void command(const uint8_t *cmds, size_t n) {
    uint8_t out[8] = { 0x00 };  // control byte: commands follow
    memcpy(out + 1, cmds, n);
    i2c_write_timeout_us(oled_i2c, oled_addr, out, n + 1, false, I2C_TIMEOUT_US);
}

#define CMD(...) do { const uint8_t c_[] = { __VA_ARGS__ }; command(c_, sizeof c_); } while (0)

void ssd1306_init(i2c_inst_t *i2c, uint8_t addr) {
    oled_i2c = i2c;
    oled_addr = addr;

    CMD(0xAE);              // display off
    CMD(0xD5, 0x80);        // clock divide / oscillator
    CMD(0xA8, 0x1F);        // multiplex: 32 rows
    CMD(0xD3, 0x00);        // display offset 0
    CMD(0x40);              // start line 0
    CMD(0x8D, 0x14);        // charge pump on
    CMD(0x20, 0x00);        // horizontal addressing mode
    CMD(0xA1);              // flip columns
    CMD(0xC8);              // flip rows
    CMD(0xDA, 0x02);        // COM pins for 128x32
    CMD(0x81, 0x8F);        // contrast
    CMD(0xD9, 0xF1);        // pre-charge
    CMD(0xDB, 0x40);        // VCOMH level
    CMD(0xA4);              // show RAM contents
    CMD(0xA6);              // not inverted

    ssd1306_clear();
    ssd1306_show();
    CMD(0xAF);              // display on
}

void ssd1306_contrast(uint8_t level) {
    CMD(0x81, level);
}

void ssd1306_power(bool on) {
    CMD(on ? 0xAF : 0xAE);  // the picture is kept while off
}

void ssd1306_clear(void) {
    memset(buf + 1, 0, sizeof buf - 1);
}

static void set_pixel(int x, int y) {
    if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT) return;
    buf[1 + (y / 8) * OLED_WIDTH + x] |= 1u << (y % 8);
}

int ssd1306_text_width(const char *s, int scale) {
    int n = 0;
    while (*s) { utf8_next(&s); n++; }
    return n ? (n * (FONT_WIDTH + 1) - 1) * scale : 0;
}

static void draw_columns(int x, int y, const uint8_t *columns, int scale) {
    for (int col = 0; col < FONT_WIDTH; col++)
        for (int row = 0; row < 8; row++)
            if (columns[col] >> row & 1)
                for (int dx = 0; dx < scale; dx++)
                    for (int dy = 0; dy < scale; dy++)
                        set_pixel(x + col * scale + dx, y + row * scale + dy);
}

static void draw_char(int x, int y, uint32_t c, int scale) {
    for (size_t i = 0; i < sizeof special_letters / sizeof special_letters[0]; i++) {
        if (special_letters[i].code == c) {
            draw_columns(x, y, special_letters[i].column, scale);
            return;
        }
    }

    const accent_t *accent = NULL;
    for (size_t i = 0; i < sizeof accented / sizeof accented[0]; i++) {
        if (accented[i].code == c) {
            c = accented[i].base;
            accent = &accents[accented[i].accent];
            break;
        }
    }
    if (c < FONT_FIRST || c > FONT_LAST) c = '?';

    uint8_t glyph[FONT_WIDTH], used = 0;
    memcpy(glyph, font5x7[c - FONT_FIRST], sizeof glyph);
    for (int col = 0; col < FONT_WIDTH; col++) {
        if (accent && !accent->below && c == 'i') glyph[col] &= ~0x03;  // the accent replaces the dot
        used |= glyph[col];
    }
    draw_columns(x, y, glyph, scale);

    if (accent) {
        int top = 0;  // first row the letter uses; leave one empty row above it
        while (top < FONT_HEIGHT && !(used >> top & 1)) top++;
        draw_columns(x, y + (accent->below ? FONT_HEIGHT : top - 3) * scale, accent->column, scale);
    }
}

void ssd1306_text(int x, int y, const char *s, int scale) {
    for (; *s; x += (FONT_WIDTH + 1) * scale) draw_char(x, y, utf8_next(&s), scale);
}

void ssd1306_text_centered(int y, const char *s, int scale) {
    ssd1306_text((OLED_WIDTH - ssd1306_text_width(s, scale)) / 2, y, s, scale);
}

void ssd1306_show(void) {
    CMD(0x21, 0, OLED_WIDTH - 1);         // column range
    CMD(0x22, 0, OLED_HEIGHT / 8 - 1);    // page range
    buf[0] = 0x40;                        // control byte: data follows
    i2c_write_timeout_us(oled_i2c, oled_addr, buf, sizeof buf, false, I2C_TIMEOUT_US);
}
