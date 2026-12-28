#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "pico/bootrom.h"
#include "tusb.h"
#include "input.h"
#include "keymap.h"
#include "leds.h"
#include "ssd1306.h"
#include "unit.h"  // generated per unit by CMakeLists.txt

// ---- Settings ----
#define BYTE_TIMEOUT_MS  15000                  // idle time before a half-typed byte (and waiting modifiers) is cleared
#define DIM_TIMEOUT_MS   (2 * BYTE_TIMEOUT_MS)  // idle time before the OLED dims
#define CLEAR_HOLD_MS    1000                   // hold both keys this long to clear
#define FLASH_HOLD_MS    1000                   // hold both keys this long at power-on for flashing mode
#define DEBOUNCE_MS      10                     // a key must be stable this long to count
#define BOOT_SCREEN_MS   3000                   // how long the boot screen shows (a key press skips it)
#define BOOT_GREETING    "Thank you"            // shown above the owner's name at boot
#define BOOT_TITLE       "0b-board"             // shown on its own if the unit has no owner

#define OLED_ADDR        0x3C  // most 128x32 modules; some use 0x3D
#define OLED_BRIGHT      0xCF  // contrast when active
#define OLED_DIM         0x01  // contrast when idle

#define BIT_FLASH_MS     120   // LED flash on the key that entered a bit
#define SENT_FLASH_MS    300   // LED flash on both keys when a byte is done

// Per-unit colours come from units.csv; these are the defaults (0xRRGGBB)
#ifndef LED_BIT_COLOUR
#define LED_BIT_COLOUR   0x0080FF  // a bit was entered
#endif
#ifndef LED_SENT_COLOUR
#define LED_SENT_COLOUR  0x00FF40  // a key was sent (or a modifier is waiting)
#endif
#define LED_ERROR_COLOUR 0xFF0000  // unused value, nothing sent
#define LED_CLEAR_COLOUR 0xFFA000  // cleared by holding both keys

#ifndef OWNER_NAME
#define OWNER_NAME ""  // set per unit in units.csv (see units.example.csv)
#endif

// ---- Pin map: keep in sync with README.md and the schematic ----
#define OLED_I2C   i2c1
#define OLED_SDA   26
#define OLED_SCL   27
#define KEY_ONE    22  // to GND, active low
#define KEY_ZERO   21  // to GND, active low
#define LED_DATA   28  // via 74AHCT1G125 to the SK6812 chain: key "1" first, then key "0"

// ---------------------------------------------------------------------------
// Keys

typedef struct {
    uint pin;
    bool down;         // debounced state
    bool raw;          // last raw reading
    uint32_t changed;  // when raw last changed (ms)
} button_t;

static button_t key_one = { KEY_ONE };
static button_t key_zero = { KEY_ZERO };

static void button_init(button_t *b) {
    gpio_init(b->pin);
    gpio_set_dir(b->pin, GPIO_IN);
    gpio_pull_up(b->pin);
}

// Returns +1 on press, -1 on release, 0 otherwise.
static int button_update(button_t *b, uint32_t now) {
    bool raw = !gpio_get(b->pin);  // active low
    if (raw != b->raw) {
        b->raw = raw;
        b->changed = now;
    } else if (raw != b->down && now - b->changed >= DEBOUNCE_MS) {
        b->down = raw;
        return raw ? 1 : -1;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// USB keyboard output: a small queue of reports, sent as the host is ready

typedef struct { uint8_t modifiers, keycode; } report_t;

#define REPORT_QUEUE_LEN 16
static report_t report_queue[REPORT_QUEUE_LEN];
static uint report_head, report_count;
static bool caps_lock_on;  // reported by the computer

static void queue_report(uint8_t modifiers, uint8_t keycode) {
    if (report_count == REPORT_QUEUE_LEN) {
        printf("report queue full, key dropped\n");
        return;
    }
    report_queue[(report_head + report_count++) % REPORT_QUEUE_LEN] = (report_t){ modifiers, keycode };
}

static void usb_send_task(void) {
    if (report_count == 0) return;
    if (tud_suspended()) {
        tud_remote_wakeup();
        return;
    }
    if (!tud_hid_ready()) return;

    report_t r = report_queue[report_head];
    uint8_t keycodes[6] = { r.keycode };
    if (tud_hid_keyboard_report(0, r.modifiers, keycodes)) {
        report_head = (report_head + 1) % REPORT_QUEUE_LEN;
        report_count--;
    }
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type,
                               uint8_t *buffer, uint16_t reqlen) {
    (void)instance; (void)report_id; (void)report_type; (void)buffer; (void)reqlen;
    return 0;
}

// The computer sends the keyboard LED state here (Caps Lock etc.)
void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type,
                           const uint8_t *buffer, uint16_t bufsize) {
    (void)instance; (void)report_id;
    if (report_type == HID_REPORT_TYPE_OUTPUT && bufsize >= 1)
        caps_lock_on = buffer[0] & KEYBOARD_LED_CAPSLOCK;
}

// ---------------------------------------------------------------------------
// Typing state

static uint8_t bits;          // bits entered so far, newest in bit 0
static uint8_t bit_count;
static uint8_t waiting_mods;  // modifiers to apply to the next key
static uint32_t last_activity;

// ---------------------------------------------------------------------------
// Display

static char status[24];     // bottom line: last key sent, "Cleared", ...
static bool screen_dirty;   // redraw needed
static bool booting = true; // boot screen showing
static bool dimmed;
static bool screen_off;     // off while the computer sleeps

static void set_status(const char *s) {
    snprintf(status, sizeof status, "%s", s);
    screen_dirty = true;
}

static void show_boot_screen(void) {
    ssd1306_clear();
    if (OWNER_NAME[0] == '\0') {
        ssd1306_text_centered(8, BOOT_TITLE, 2);
    } else {
        ssd1306_text_centered(0, BOOT_GREETING, 1);
        if (ssd1306_text_width(OWNER_NAME, 2) <= OLED_WIDTH)
            ssd1306_text_centered(14, OWNER_NAME, 2);
        else
            ssd1306_text_centered(18, OWNER_NAME, 1);
    }
    ssd1306_show();
}

static void draw_main_screen(void) {
    // Top: bits so far, big, as "0110 0___"
    char shown[10];
    for (int i = 0, j = 0; i < 8; i++) {
        if (i == 4) shown[j++] = ' ';
        shown[j++] = i < bit_count ? '0' + (bits >> (bit_count - 1 - i) & 1) : '_';
        shown[j] = '\0';
    }

    // Middle: modifiers waiting for the next key
    char mods[24] = "";
    if (waiting_mods & (KEYBOARD_MODIFIER_LEFTCTRL | KEYBOARD_MODIFIER_RIGHTCTRL)) strcat(mods, "Ctrl+");
    if (waiting_mods & (KEYBOARD_MODIFIER_LEFTSHIFT | KEYBOARD_MODIFIER_RIGHTSHIFT)) strcat(mods, "Shift+");
    if (waiting_mods & (KEYBOARD_MODIFIER_LEFTALT | KEYBOARD_MODIFIER_RIGHTALT)) strcat(mods, "Alt+");
    if (waiting_mods & (KEYBOARD_MODIFIER_LEFTGUI | KEYBOARD_MODIFIER_RIGHTGUI)) strcat(mods, "Win+");

    ssd1306_clear();
    ssd1306_text_centered(0, shown, 2);
    ssd1306_text(0, 17, mods, 1);
    ssd1306_text(0, 25, status, 1);
    ssd1306_show();
}

static void set_screen_off(bool off) {
    if (off == screen_off) return;
    ssd1306_power(!off);
    screen_off = off;
}

static void display_task(uint32_t now) {
    if (booting && now >= BOOT_SCREEN_MS) {
        booting = false;
        leds_set(0, 0);
        screen_dirty = true;
    }
    if (!booting && screen_dirty) {
        draw_main_screen();
        screen_dirty = false;
    }
    if (!dimmed && now - last_activity >= DIM_TIMEOUT_MS) {
        ssd1306_contrast(OLED_DIM);
        dimmed = true;
    }

    // Follow the computer in and out of sleep. A key press lights the screen
    // while it sleeps (see wake), until the keys go idle again.
    static bool was_asleep;
    bool asleep = tud_suspended();
    if (asleep != was_asleep) {
        was_asleep = asleep;
        set_screen_off(asleep);
    } else if (asleep && dimmed) {
        set_screen_off(true);
    }
}

static void wake(void) {
    if (booting) {  // a key press skips the boot screen
        booting = false;
        leds_set(0, 0);
    }
    screen_dirty = true;
    if (dimmed) {
        ssd1306_contrast(OLED_BRIGHT);
        dimmed = false;
    }
    set_screen_off(false);
}

// ---------------------------------------------------------------------------
// Typing

static const char *to_binary(uint8_t v, uint8_t count) {
    static char s[9];
    for (uint8_t i = 0; i < count; i++) s[i] = (v >> (count - 1 - i)) & 1 ? '1' : '0';
    s[count] = '\0';
    return s;
}

static void clear_all(const char *why) {
    bits = bit_count = waiting_mods = 0;
    set_status(why);
    printf("%s\n", why);
}

static bool is_letter(uint8_t v) {
    return (v >= 'A' && v <= 'Z') || (v >= 'a' && v <= 'z');
}

static void handle_byte(uint8_t v) {
    key_action_t a = keymap_action(v);
    char name[16];
    char line[sizeof status];
    keymap_name(v, name, sizeof name);

    switch (a.kind) {
        case KEY_MODIFIER:
            waiting_mods ^= a.modifiers;  // typing it again cancels it
            if (waiting_mods & a.modifiers) {
                snprintf(line, sizeof line, "%s = %d", name, v);
                leds_flash(LED_SENT_COLOUR, LED_SENT_COLOUR, SENT_FLASH_MS);
            } else {
                snprintf(line, sizeof line, "%s off", name);
            }
            break;

        case KEY_PRESS: {
            uint8_t mods = a.modifiers | waiting_mods;
            // With Caps Lock on, flip Shift for letters so the binary still decides the case.
            // Skipped when Ctrl/Alt/Win are held, so Ctrl+c stays Ctrl+c.
            const uint8_t shifts = KEYBOARD_MODIFIER_LEFTSHIFT | KEYBOARD_MODIFIER_RIGHTSHIFT;
            if (caps_lock_on && is_letter(v) && !(mods & ~shifts))
                mods = (mods & shifts) ? 0 : KEYBOARD_MODIFIER_LEFTSHIFT;

            queue_report(mods, a.keycode);
            queue_report(0, 0);  // release
            waiting_mods = 0;
            snprintf(line, sizeof line, "%s = %d", name, v);
            leds_flash(LED_SENT_COLOUR, LED_SENT_COLOUR, SENT_FLASH_MS);
            break;
        }

        default:
            snprintf(line, sizeof line, "%d: no key", v);
            leds_flash(LED_ERROR_COLOUR, LED_ERROR_COLOUR, SENT_FLASH_MS);
            break;
    }
    set_status(line);
    printf("%s: %s\n", to_binary(v, 8), line);
}

static void add_bit(uint8_t bit) {
    bits = (uint8_t)(bits << 1) | bit;
    bit_count++;
    screen_dirty = true;
    if (bit)
        leds_flash(LED_BIT_COLOUR, 0, BIT_FLASH_MS);
    else
        leds_flash(0, LED_BIT_COLOUR, BIT_FLASH_MS);
    printf("%s\n", to_binary(bits, bit_count));

    if (bit_count == 8) {
        handle_byte(bits);
        bits = bit_count = 0;
    }
}

static void input_task(uint32_t now) {
    int one = button_update(&key_one, now);
    int zero = button_update(&key_zero, now);
    bool skipping_boot = booting && (one > 0 || zero > 0);

    if (one || zero) last_activity = now;
    if (one > 0 || zero > 0) wake();

    input_result_t in = input_update(zero, one, now, CLEAR_HOLD_MS);
    if (skipping_boot) input_discard();  // that press only skips the boot screen
    for (int i = 0; i < in.count; i++) add_bit(in.bits[i]);
    if (in.clear) {
        clear_all("Cleared");
        leds_flash(LED_CLEAR_COLOUR, LED_CLEAR_COLOUR, SENT_FLASH_MS);
    }

    if ((bit_count || waiting_mods) && now - last_activity >= BYTE_TIMEOUT_MS)
        clear_all("Timed out");
}

// ---------------------------------------------------------------------------

// Both keys held while plugging in: restart as the RPI-RP2 drive, ready for a
// new UF2, without needing the BOOTSEL button.
static void check_flash_mode(void) {
    uint32_t start = to_ms_since_boot(get_absolute_time());
    while (!gpio_get(KEY_ONE) && !gpio_get(KEY_ZERO)) {
        if (to_ms_since_boot(get_absolute_time()) - start >= FLASH_HOLD_MS) {
            ssd1306_clear();
            ssd1306_text_centered(8, "Flash mode", 2);
            ssd1306_show();
            leds_set(LED_CLEAR_COLOUR, LED_CLEAR_COLOUR);
            sleep_ms(2);  // let the LED data go out
            reset_usb_boot(0, 0);
        }
        sleep_ms(1);
    }
}

int main(void) {
    stdio_init_all();
    button_init(&key_one);
    button_init(&key_zero);
    sleep_ms(50);  // the OLED powers up, and the key debounce capacitors charge

    i2c_init(OLED_I2C, 400 * 1000);
    gpio_set_function(OLED_SDA, GPIO_FUNC_I2C);
    gpio_set_function(OLED_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(OLED_SDA);
    gpio_pull_up(OLED_SCL);
    ssd1306_init(OLED_I2C, OLED_ADDR);
    ssd1306_contrast(OLED_BRIGHT);

    leds_init(LED_DATA);
    check_flash_mode();
    leds_set(LED_SENT_COLOUR, LED_SENT_COLOUR);  // lit during the boot screen
    tusb_init();

    show_boot_screen();
    printf("0b-board for %s\n", OWNER_NAME[0] ? OWNER_NAME : "anyone");

    while (true) {
        uint32_t now = to_ms_since_boot(get_absolute_time());
        tud_task();
        input_task(now);
        usb_send_task();
        leds_task();
        display_task(now);
    }
}
