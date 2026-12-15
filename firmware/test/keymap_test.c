// Host-side check that keymap.c matches docs/keymap.csv. Run test/run.sh.
// Prints the CSV's first four columns from the firmware's own keymap, and
// fails if a value has a name but no action (or the other way round).
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "keymap.h"

int main(void) {
    int errors = 0;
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
