#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"

// Pin map: keep in sync with README.md and hardware/0b-board PCB.kicad_sch
#define OLED_I2C   i2c0
#define OLED_SDA   4
#define OLED_SCL   5
#define KEY_ONE    14  // to GND, active low
#define KEY_ZERO   15  // to GND, active low
#define LED_DATA   16  // via 74AHCT1G125 to SK6812 chain (not used yet)

static void key_init(uint pin) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
    gpio_pull_up(pin);
}

int main(void) {
    stdio_init_all();

    i2c_init(OLED_I2C, 400 * 1000);
    gpio_set_function(OLED_SDA, GPIO_FUNC_I2C);
    gpio_set_function(OLED_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(OLED_SDA);
    gpio_pull_up(OLED_SCL);

    key_init(KEY_ONE);
    key_init(KEY_ZERO);

    printf("0b-board for %s\n", OWNER_NAME);

    while (true) {
        // TODO: debounce keys, build byte, send via TinyUSB HID, update OLED/LEDs
        sleep_ms(10);
    }
}
