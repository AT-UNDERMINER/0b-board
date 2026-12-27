// Host-side check of input.c: bit order, overlapping keys and hold-to-clear.
// Each step is time (ms), key and direction. Run test/run.sh.
#include <stdio.h>
#include <string.h>
#include "input.h"

typedef struct { uint32_t at; char key; int edge; } step_t;  // key '0' or '1', 'd' = discard

static int errors;

// Runs the steps with 1 ms loops; the output is the bits entered, with C for a clear.
static void check(const char *name, const char *expected, const step_t *steps, int n) {
    static uint32_t now = 1000;
    char got[32] = "";
    uint32_t end = steps[n - 1].at + 10;
    for (uint32_t t = 0; t <= end; t++) {
        int zero = 0, one = 0, discard = 0;
        for (int i = 0; i < n; i++) {
            if (steps[i].at != t) continue;
            if (steps[i].key == '0') zero = steps[i].edge;
            if (steps[i].key == '1') one = steps[i].edge;
            if (steps[i].key == 'd') discard = 1;
        }
        input_result_t r = input_update(zero, one, now + t, 1000);
        if (discard) input_discard();
        for (int i = 0; i < r.count; i++) strcat(got, r.bits[i] ? "1" : "0");
        if (r.clear) strcat(got, "C");
    }
    now += end + 1;
    if (strcmp(got, expected)) {
        fprintf(stderr, "%s: expected \"%s\", got \"%s\"\n", name, expected, got);
        errors++;
    }
}

#define CHECK(name, expected, ...) do { const step_t s[] = { __VA_ARGS__ }; \
    check(name, expected, s, sizeof s / sizeof s[0]); } while (0)

int main(void) {
    CHECK("separate presses", "10", {0,'1',1}, {50,'1',-1}, {100,'0',1}, {150,'0',-1});
    CHECK("overlap, first released first", "10", {0,'1',1}, {50,'0',1}, {60,'1',-1}, {90,'0',-1});
    CHECK("overlap, second released first", "10", {0,'1',1}, {50,'0',1}, {60,'0',-1}, {90,'1',-1});
    CHECK("overlap, starting with 0", "01", {0,'0',1}, {50,'1',1}, {60,'1',-1}, {90,'0',-1});
    CHECK("overlap, released together", "10", {0,'1',1}, {50,'0',1}, {60,'0',-1}, {60,'1',-1});
    CHECK("rolling 1010", "1010", {0,'1',1}, {40,'0',1}, {50,'1',-1}, {80,'1',1}, {90,'0',-1},
          {120,'0',1}, {130,'1',-1}, {160,'0',-1});
    CHECK("one key held, other repeated", "011", {0,'0',1}, {10,'1',1}, {20,'1',-1}, {30,'1',1},
          {40,'1',-1}, {50,'0',-1});
    CHECK("long press of one key is still a bit", "1", {0,'1',1}, {3000,'1',-1});
    CHECK("hold both clears once, enters nothing", "C", {0,'1',1}, {5,'0',1}, {3000,'1',-1}, {3010,'0',-1});
    CHECK("just under the clear time", "10", {0,'1',1}, {5,'0',1}, {1000,'1',-1}, {1001,'0',-1});
    CHECK("typing works after a clear", "C1", {0,'1',1}, {0,'0',1}, {1100,'1',-1}, {1110,'0',-1},
          {1200,'1',1}, {1250,'1',-1});
    CHECK("discarded press enters nothing", "0", {0,'1',1}, {0,'d',0}, {50,'1',-1}, {100,'0',1}, {150,'0',-1});
    if (!errors) puts("input.c: typing, overlap and clearing are correct");
    return errors ? 1 : 0;
}
