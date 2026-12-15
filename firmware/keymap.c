#include "keymap.h"

#include <stdbool.h>
#include <stdio.h>
#include "class/hid/hid.h"

// 0-127: ASCII, typed as on a US layout. {needs shift, keycode}
static const uint8_t ascii_to_hid[128][2] = { HID_ASCII_TO_KEYCODE };

// 128-135: modifiers, in HID modifier bit order
#define MODIFIER_FIRST 0x80
static const char *const modifier_names[8] = {
    "Left Ctrl", "Left Shift", "Left Alt", "Left Win/Cmd",
    "Right Ctrl", "Right Shift", "Right Alt", "Right Win/Cmd",
};

// 136-146: arrows and navigation
#define NAV_FIRST 0x88
static const struct { uint8_t keycode; const char *name; } nav_keys[] = {
    { HID_KEY_ARROW_UP, "Up" },       { HID_KEY_ARROW_DOWN, "Down" },
    { HID_KEY_ARROW_LEFT, "Left" },   { HID_KEY_ARROW_RIGHT, "Right" },
    { HID_KEY_HOME, "Home" },         { HID_KEY_END, "End" },
    { HID_KEY_PAGE_UP, "Page Up" },   { HID_KEY_PAGE_DOWN, "Page Down" },
    { HID_KEY_INSERT, "Insert" },     { HID_KEY_CAPS_LOCK, "Caps Lock" },
    { HID_KEY_PRINT_SCREEN, "Print Screen" },
};
#define NAV_COUNT (sizeof nav_keys / sizeof nav_keys[0])

// 161-172: F1-F12 (0b1010 followed by the F number)
#define FKEY_BASE 0xA0
#define FKEY_COUNT 12

// ASCII 1-26 are Ctrl+A..Ctrl+Z, except the ones that are real keys
// (Backspace, Tab, Enter), which the ASCII table already covers.
static bool is_ctrl_shortcut(uint8_t v) {
    return v >= 1 && v <= 26 && ascii_to_hid[v][1] == 0;
}

key_action_t keymap_action(uint8_t v) {
    key_action_t a = { KEY_UNUSED, 0, 0 };

    if (is_ctrl_shortcut(v)) {
        a = (key_action_t){ KEY_PRESS, KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_A + v - 1 };
    } else if (v < 128) {
        if (ascii_to_hid[v][1])
            a = (key_action_t){ KEY_PRESS, ascii_to_hid[v][0] ? KEYBOARD_MODIFIER_LEFTSHIFT : 0,
                                ascii_to_hid[v][1] };
    } else if (v < MODIFIER_FIRST + 8) {
        a = (key_action_t){ KEY_MODIFIER, 1u << (v - MODIFIER_FIRST), 0 };
    } else if (v >= NAV_FIRST && v < NAV_FIRST + NAV_COUNT) {
        a = (key_action_t){ KEY_PRESS, 0, nav_keys[v - NAV_FIRST].keycode };
    } else if (v > FKEY_BASE && v <= FKEY_BASE + FKEY_COUNT) {
        a = (key_action_t){ KEY_PRESS, 0, HID_KEY_F1 + v - FKEY_BASE - 1 };
    }
    return a;
}

void keymap_name(uint8_t v, char *out, size_t len) {
    const char *name = "";

    if (is_ctrl_shortcut(v)) {
        snprintf(out, len, "Ctrl+%c", 'A' + v - 1);
        return;
    } else if (v > ' ' && v < 127) {
        snprintf(out, len, "%c", v);
        return;
    } else if (v > FKEY_BASE && v <= FKEY_BASE + FKEY_COUNT) {
        snprintf(out, len, "F%d", v - FKEY_BASE);
        return;
    } else if (v >= MODIFIER_FIRST && v < MODIFIER_FIRST + 8) {
        name = modifier_names[v - MODIFIER_FIRST];
    } else if (v >= NAV_FIRST && v < NAV_FIRST + NAV_COUNT) {
        name = nav_keys[v - NAV_FIRST].name;
    } else {
        switch (v) {
            case ' ':  name = "Space"; break;
            case 8:    name = "Backspace"; break;
            case 9:    name = "Tab"; break;
            case 10:
            case 13:   name = "Enter"; break;
            case 27:   name = "Esc"; break;
            case 127:  name = "Delete"; break;
        }
    }
    snprintf(out, len, "%s", name);
}
