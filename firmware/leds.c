#include "leds.h"

#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "sk6812.pio.h"

#ifndef LED_BRIGHTNESS
#define LED_BRIGHTNESS 64  // 0-255; full brightness is glaring through a keycap
#endif

static PIO pio = pio0;
static uint sm;
static absolute_time_t off_at;
static bool flashing;

void leds_init(uint pin) {
    uint offset = pio_add_program(pio, &sk6812_program);
    sm = pio_claim_unused_sm(pio, true);

    pio_gpio_init(pio, pin);
    pio_sm_set_consecutive_pindirs(pio, sm, pin, 1, true);

    pio_sm_config c = sk6812_program_get_default_config(offset);
    sm_config_set_sideset_pins(&c, pin);
    sm_config_set_out_shift(&c, false, true, 24);  // MSB first, autopull 24 bits
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    int cycles_per_bit = sk6812_T1 + sk6812_T2 + sk6812_T3;
    sm_config_set_clkdiv(&c, clock_get_hz(clk_sys) / (800000.0f * cycles_per_bit));

    pio_sm_init(pio, sm, offset, &c);
    pio_sm_set_enabled(pio, sm, true);

    leds_set(0, 0);
}

static void put(uint32_t rgb) {
    uint32_t r = (rgb >> 16 & 0xFF) * LED_BRIGHTNESS / 255;
    uint32_t g = (rgb >> 8 & 0xFF) * LED_BRIGHTNESS / 255;
    uint32_t b = (rgb & 0xFF) * LED_BRIGHTNESS / 255;
    // SK6812 expects green, red, blue; the top 24 bits of the word are shifted out
    pio_sm_put_blocking(pio, sm, (g << 24) | (r << 16) | (b << 8));
}

void leds_set(uint32_t key_one, uint32_t key_zero) {
    // The LEDs latch after >80 us of low; wait so back-to-back updates aren't merged
    static absolute_time_t next_frame;
    sleep_until(next_frame);
    put(key_one);
    put(key_zero);
    next_frame = make_timeout_time_us(60 + 100);  // 48 bits at 1.25 us, plus latch time
    flashing = false;
}

void leds_flash(uint32_t key_one, uint32_t key_zero, uint32_t ms) {
    leds_set(key_one, key_zero);
    off_at = make_timeout_time_ms(ms);
    flashing = true;
}

void leds_task(void) {
    if (flashing && time_reached(off_at)) leds_set(0, 0);
}
