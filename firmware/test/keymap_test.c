// Host-side check that keymap.c matches docs/keymap.csv. Run test/run.sh.
// Prints the CSV's first four columns from the firmware's own keymap, and
// fails if a value has a name but no action (or the other way round), or if a
// key sends the wrong USB keycode.
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "keymap.h"

#define CTRL  0x01
#define SHIFT 0x02

static int errors;

static void expect(int v, uint8_t modifiers, uint8_t keycode) {
    key_action_t a = keymap_action((uint8_t)v);
    if (a.kind != KEY_PRESS || a.modifiers != modifiers || a.keycode != keycode) {
        fprintf(stderr, "value %d: sends modifiers 0x%02X keycode 0x%02X, expected 0x%02X 0x%02X\n",
                v, a.modifiers, a.keycode, modifiers, keycode);
        errors++;
    }
}

// Expected codes are from the USB HID usage tables, not from TinyUSB's names,
// so this is independent of keymap.c.
static void check_keycodes(void) {
    // US layout: keycodes 0x04-0x27 and 0x2C-0x38, plain and shifted (0x32 is not on US keyboards)
    static const char plain[]   = "abcdefghijklmnopqrstuvwxyz1234567890" " -=[]\\" "\x01" ";'`,./";
    static const char shifted[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()" "\x01" "_+{}|" "\x01" ":\"~<>?";
    for (int i = 0; plain[i]; i++) {
        uint8_t code = (uint8_t)(i < 36 ? 0x04 + i : 0x2C + i - 36);
        if (plain[i] != 1) expect(plain[i], 0, code);
        if (shifted[i] != 1) expect(shifted[i], SHIFT, code);
    }

    expect(8, 0, 0x2A);    // Backspace
    expect(9, 0, 0x2B);    // Tab
    expect(10, 0, 0x28);   // Enter
    expect(13, 0, 0x28);   // Enter
    expect(27, 0, 0x29);   // Esc
    expect(127, 0, 0x4C);  // Delete
    for (int v = 1; v <= 26; v++)
        if (v != 8 && v != 9 && v != 10 && v != 13) expect(v, CTRL, (uint8_t)(0x04 + v - 1));

    // Up, Down, Left, Right, Home, End, Page Up, Page Down, Insert, Caps Lock, Print Screen
    static const uint8_t nav[] = { 0x52, 0x51, 0x50, 0x4F, 0x4A, 0x4D, 0x4B, 0x4E, 0x49, 0x39, 0x46 };
    for (int i = 0; i < 11; i++) expect(136 + i, 0, nav[i]);
    for (int i = 1; i <= 12; i++) expect(160 + i, 0, (uint8_t)(0x3A + i - 1));  // F1-F12

    for (int i = 0; i < 8; i++) {
        key_action_t a = keymap_action((uint8_t)(128 + i));
        if (a.kind != KEY_MODIFIER || a.modifiers != 1 << i) {
            fprintf(stderr, "value %d: wrong modifier\n", 128 + i);
            errors++;
        }
    }
}

int main(void) {
    check_keycodes();
    for (int v = 0; v < 256; v++) {
        char name[32];
        keymap_name((uint8_t)v, name, sizeof name);
        key_action_t a = keymap_action((uint8_t)v);

        bool has_name = name[0] != '\0';
        bool has_action = a.kind != KEY_UNUSED &&
                          (a.kind == KEY_MODIFIER ? a.modifiers != 0 : a.keycode != 0);
        if (has_name != has_action) {
            fprintf(stderr, "value %d: name \"%s\" but action kind %d keycode %d\n",
                    v, name, a.kind, a.keycode);
            errors++;
        }

        char bin[9];
        for (int i = 0; i < 8; i++) bin[i] = (v >> (7 - i)) & 1 ? '1' : '0';
        bin[8] = '\0';

        printf("%s,%d,0x%02X,", bin, v, v);
        if (strpbrk(name, "\",")) {
            putchar('"');
            for (char *c = name; *c; c++) {
                if (*c == '"') putchar('"');
                putchar(*c);
            }
            putchar('"');
        } else {
            fputs(name, stdout);
        }
        putchar('\n');
    }
    return errors ? 1 : 0;
}
