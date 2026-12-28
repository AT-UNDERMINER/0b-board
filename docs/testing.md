# Breadboard test checklist

Test the firmware on a breadboard while the v1.0 boards are being made. The pins match the PCB.

**27 December 2026:** the keys, screen and typing work on a breadboard Pico with the 10 kΩ and 4.7 kΩ resistors but no capacitors. The LED data signal on GP28 was checked with an oscilloscope: one key press sends 48 pulses at 795 kHz over about 60 µs, 3.44 V peak, as expected for two SK6812 LEDs. No LEDs have been connected yet. Tick off the individual checks below as they're done.

## Wiring

| Part | Connect to |
|---|---|
| Key "1" | GP22 (pin 29) and GND |
| Key "0" | GP21 (pin 27) and GND |
| OLED GND, VCC | GND, 3V3 (pin 36) |
| OLED SCL, SDA | GP27 (pin 32), GP26 (pin 31) |
| LED data | GP28 (pin 34) → 74AHCT1G125 → 330 Ω → LED "1" DIN, then LED "1" DOUT → LED "0" DIN |
| LED and level shifter power | VBUS (pin 40, 5 V) and GND, 100 nF at each part |
| Debug output (optional) | GP0 (pin 1) → USB-serial adapter RX, 115200 baud, 3.3 V |

- Check the pin order printed on the OLED before powering it.
- The keys work with nothing but the switch, using the Pico's internal pull-ups. To test the PCB's real circuit, add its debounce parts to each key: 10 kΩ from the switch to 3V3, 4.7 kΩ from the switch to the GPIO, and 1 µF from the GPIO to GND.
- The SK6812MINI-E doesn't fit a breadboard. Two WS2812B LEDs on a breakout or strip use the same data format and can stand in.
- The level shifter's enable pin (1) goes to GND.

Flash `firmware/build/0b-board-dev.uf2`: hold BOOTSEL, plug in, and copy it to the `RPI-RP2` drive.

## Power-on and display

- [ ] "Thank you" and the name (or just "0b-board" on a unit with no owner) show for 3 seconds, the right way up
- [ ] The boot screen stays for the full 3 seconds with no key touched (no false press at power-on)
- [ ] A key press skips the boot screen and enters no bit
- [ ] OLED address is `0x3C` (blank screen: try `0x3D` in `OLED_ADDR`)
- [ ] The keyboard still types with the OLED unplugged
- [ ] The OLED dims after 30 seconds, and a key press wakes it

## Keys

- [ ] Each press enters exactly one bit, over at least 50 presses per key
- [ ] Fast, overlapping presses enter every bit in the order pressed
- [ ] Holding both keys for 1 second clears the byte and enters nothing
- [ ] A half-typed byte clears after 15 seconds
- [ ] Holding both keys while plugging in shows "Flash mode" and the `RPI-RP2` drive appears

## USB

- [ ] Recognised on Windows
- [ ] Recognised on macOS
- [ ] Recognised on Linux
- [ ] `01100001` types `a`; `01000001` types `A`
- [ ] Symbols: `!` `@` `#` `"` `\` `|` `~` (computer set to a US layout)
- [ ] Enter, Backspace, Tab, Esc, Delete
- [ ] Ctrl+C (`00000011`) and Ctrl+V (`00010110`)
- [ ] Stacked modifiers: `10000000` `10000001` `01110100` sends Ctrl+Shift+T
- [ ] Arrows, Home, End, Page Up, Page Down, F1–F12
- [ ] An unused value (such as `11111111`) shows "no key" and types nothing
- [ ] With Caps Lock on, Windows still types the case given by the binary
- [ ] With Caps Lock on, note what a Mac does with `01100001` (expected: `A`)
- [ ] The OLED turns off when the computer sleeps and back on when it wakes
- [ ] Typing a full byte wakes a sleeping computer

## LEDs

- [ ] LED "1" is the first in the chain and flashes for the "1" key
- [ ] Colours are right: blue for a bit, green for a key sent, red for no key, amber for cleared
- [ ] Brightness is comfortable (`LED_BRIGHTNESS` in `leds.c`); check again through a keycap

## Flash script

- [ ] `.\flash.ps1 dev` finds the drive, copies the file and the board restarts

## v1.0 PCB only

- [ ] Every footprint fits its part
- [ ] LEDs line up with the switch windows and shine through the keycaps
- [ ] The OLED fits and sits level
- [ ] The 10 mm standoffs leave room under the board for the sockets and SMD parts
- [ ] SWD connector and test points work
