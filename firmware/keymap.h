// Byte -> key mapping. The spec is docs/keymap.md; test/keymap_test.c checks
// this file against docs/keymap.csv.
#pragma once

#include <stddef.h>
#include <stdint.h>

typedef enum {
    KEY_UNUSED,    // nothing is sent
    KEY_PRESS,     // send keycode with modifiers
    KEY_MODIFIER,  // wait, and apply to the next key (modifiers holds the bit)
} key_kind_t;

typedef struct {
    key_kind_t kind;
    uint8_t modifiers;  // HID modifier bits (KEYBOARD_MODIFIER_*)
    uint8_t keycode;    // HID keycode (HID_KEY_*), 0 if none
} key_action_t;

key_action_t keymap_action(uint8_t value);

// Short name for the display, e.g. "a", "Enter", "Ctrl+C", "F5".
// Empty string if the value is unused.
void keymap_name(uint8_t value, char *out, size_t len);
