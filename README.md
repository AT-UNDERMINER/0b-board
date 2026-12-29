# 0b-board

A two-key binary keyboard. Type one bit at a time on a **1** key and a **0** key. After the eighth bit, the matching ASCII character is sent to the computer as a normal USB keypress.

Built as a thank-you gift for my university lecturers. I'm making 10 units: six personalised for lecturers and four plain ones for friends.

![3D render of the finished keyboard on its base plate](docs/keyboard.png)

> **Status:** 🟡 v1.0 PCBs ordered (December 2026). The keys, screen and USB typing work on a breadboard. The LED data signal looks right on an oscilloscope, but no LEDs have been connected yet. The PCB itself hasn't been tested.

---

## How it works

1. Press **1** or **0** to enter a bit (MSB first).
2. The OLED shows the bits entered so far (e.g. `0110 0___`), any waiting modifiers, and the last key sent with its decimal value.
3. On the 8th bit, the byte is sent over USB HID as a keystroke, e.g. `01100001` → `a`.
4. The RGB LED under each key gives feedback: the key you pressed flashes when its bit registers, both flash in a second colour when a key is sent, red for a value with no key, and amber when cleared.
5. Hold both keys for a second to clear the current byte (and any waiting modifiers) and start again.
6. A half-typed byte clears itself after 15 seconds with no key presses (`BYTE_TIMEOUT_MS` in the firmware).
7. After twice that time with no key presses (30 seconds), the OLED dims to protect it from burn-in. The next key press wakes it. It turns off while the computer sleeps.

It shows up as a standard USB keyboard, so it needs no drivers. Keystrokes assume the computer uses a **US keyboard layout**. On other layouts, letters and numbers still work, but a few symbols (such as `@ " # \ |`) come out as different characters.

With Caps Lock on, the binary still decides the case on Windows and Linux. macOS ignores Shift while Caps Lock is on, so lowercase letters are expected to come out as capitals there.

## Keymap

Values starting with `0` (0–127) are real ASCII. Values starting with `1` (128–255) are special keys: modifiers (Ctrl, Shift, Alt, Win), arrows, Home/End/Page Up/Page Down and F1–F12. ASCII control codes do what ASCII says: `00001101` is Enter, `00001000` is Backspace, and `00000011` (Ctrl+C) copies.

The full table is in [docs/keymap.md](docs/keymap.md). [docs/keymap.csv](docs/keymap.csv) has all 256 values and is the source for the lookup table engraved on the base plate.

## Hardware

| Top | Bottom |
|---|---|
| ![Top of the PCB](docs/board-top.png) | ![Bottom of the PCB](docs/board-bottom.png) |

The Pico, screen and keys go on the top. Everything else is on the bottom. ![3D render of the assembled PCB](docs/board-3d.png)

The keycaps in the renders are simple placeholders. The 3D models are in [hardware/3d](hardware/3d).

The full schematic is in [docs/schematic.pdf](docs/schematic.pdf).

| Part | Choice | Notes |
|---|---|---|
| MCU | Raspberry Pi Pico (RP2040) | Soldered flat on its castellated pads, on the top of the PCB |
| Display | 0.91" 128×32 SSD1306 OLED, I2C, white | 4-pin module on the top of the PCB. Pin order GND, VCC, SCL, SDA |
| Switches | 2× Gateron G Pro 3.0 | Brown (tactile) or blue (clicky). Clear housing, so the LED shines through |
| Sockets | 2× Kailh MX hot-swap sockets | Switches can be swapped without soldering |
| Key lighting | 2× SK6812MINI-E (reverse-mount RGB) | Shines up through the PCB into the switch's LED window |
| Level shifter | 74AHCT1G125 | Shifts the 3.3 V data signal up to 5 V for the LEDs |
| Keycaps | 2× clear relegendable caps | A printed "1" or "0" goes under the clear top |
| PCB | Custom, designed in KiCad | 80 × 65 mm, 2 layers, black with a lead-free HASL finish. Forms the top face of the device |

### Pin map

| Function | Pico pin | GPIO | Notes |
|---|---|---|---|
| OLED SDA | 31 | GP26 | I2C1 |
| OLED SCL | 32 | GP27 | I2C1 |
| OLED VCC | 36 | 3V3 | |
| Key "1" | 29 | GP22 | Switch to GND, external pull-up and debounce |
| Key "0" | 27 | GP21 | Switch to GND, external pull-up and debounce |
| Debug UART TX | 1 | GP0 | UART0 to pin 6 of the debug connector, since USB is used by HID |
| Debug connector | 30, SWD pads | RUN, SWDIO, SWCLK | Tag-Connect TC2030-NL (J2), with 3V3 and GND |
| LED data | 34 | GP28 | → 74AHCT1G125 → 330 Ω → LED "1" DIN → DOUT → LED "0" DIN |
| LED + shifter power | 40 | VBUS (5 V) | |
| Ground | 3, 8, 13, 18, 23, 28, 33, 38 | GND | |

### Schematic notes

- 100 nF decoupling capacitor at each LED and at the level shifter, plus a 10 µF bulk capacitor on the 5 V rail. The 3.3 V rail has 100 nF and 10 µF.
- Each key switches to GND, so a pressed key reads low. It has a 10 kΩ pull-up to 3.3 V, then 4.7 kΩ in series and 1 µF to GND at the GPIO for debouncing.
- The 4.7 kΩ I2C pull-ups (R5, R6) are not fitted; OLED modules normally have their own.
- Test points: 5 V, 3.3 V, GND, both keys, and the LED data after the level shifter and after the last LED.
- Two LEDs draw under 120 mA even at full white, well within what VBUS can supply.
- The USB port sits at the board edge.

## Enclosure

A sandwich build, held together at the four corner holes. The base plate is 82 × 67 mm, 1 mm bigger than the PCB on each side, with 3.4 mm holes and 4 mm corners. The Fusion model and the STEP files are in [enclosure](enclosure).

```
  [ keycaps ]
  [ M3 × 6 mm button-head screws ]
  [ PCB (top face): Pico, switches, OLED ]
  [ 10 mm M3 brass standoffs, female-female ]
  [ 3 mm anodised aluminium base plate, laser cut + engraved ]
  [ 3D-printed TPU feet ]
  [ M3 × 10 mm button-head screws, up through the feet and plate ]
```

The PCB is identical for every unit. The underside of each base plate is laser-engraved with a lookup table of every code. The lecturers' plates also have a thank you and their name. `^A` means Ctrl+A.

![Preview of the engraved underside of the base plate](docs/base-plate.png)

[make_engraving.py](enclosure/engraving/make_engraving.py) makes a DXF and a drawing for each lecturer from [docs/keymap.csv](docs/keymap.csv) and the firmware's `units.csv`. The output has names in it, so it's git-ignored.

## Personalisation

Each unit is personalised without changing the PCB:

- **Base plate engraving:** a thank you and the lecturer's name, around the lookup table. Units that aren't for lecturers have the table only.
- **OLED boot screen:** "Thank you" and the lecturer's name for 3 seconds at power-on. Set per unit at build time (up to 21 characters; 10 or fewer show in large text). Accented Latin letters work. A unit with no owner just shows "0b-board".
- **LED colour scheme:** the bit and sent colours can be set for each unit.

## Firmware

Written in **C with the Raspberry Pi Pico SDK**. It's the platform I was taught C on, so it fits the gift.

- [x] Debounced keys, bit entry, both-keys clear, byte timeout
- [x] USB boot keyboard via TinyUSB, with the [keymap](docs/keymap.md), waiting modifiers and Caps Lock correction
- [x] One firmware image per unit from a local `units.csv`
- [x] SSD1306 OLED over `hardware/i2c`: bits, modifiers, last key, boot screen, dimming
- [x] SK6812 LEDs through PIO, with colours per unit
- [x] Flashing mode without the BOOTSEL button (hold both keys while plugging in)

The keys, screen and USB typing have been tested on a breadboard Pico, without the debounce capacitors. The LED data signal has been checked with an oscilloscope, but not with real LEDs yet. The full checklist and breadboard wiring are in [docs/testing.md](docs/testing.md).

Settings are `#define`s at the top of [firmware/main.c](firmware/main.c): timings (`BYTE_TIMEOUT_MS`, `DIM_TIMEOUT_MS`, `CLEAR_HOLD_MS`, `FLASH_HOLD_MS`, `DEBOUNCE_MS`, `BOOT_SCREEN_MS`), the boot greeting, the OLED address (`0x3C`) and contrast, and the LED colours and flash times. LED brightness is `LED_BRIGHTNESS` in `leds.c`. Debug output goes to UART0 (GP0, 115200 baud), because USB is used by the keyboard.

### Per-unit builds

Each board is a line in a unit list: an id, optionally the owner's name for the boot screen, and optionally the name the computer shows for the keyboard (default `0b-board`, set by `DEFAULT_USB_NAME` in `CMakeLists.txt`) and the two LED colours. See the comments in the example file.

The repo only has [firmware/units.example.csv](firmware/units.example.csv). Copy it to `firmware/units.csv` and put the real boards there. `units.csv` is git-ignored, so names never get committed; keep your own backup. Save it as UTF-8 if a name has accents. The build and the flash script use `units.csv` when it exists, otherwise the example. After creating or editing `units.csv`, re-run the CMake configure step. One build makes a UF2 for every line:

```bash
cd firmware
cmake -B build -G Ninja
cmake --build build      # build/0b-board-<id>.uf2 for each unit
```

The Raspberry Pi Pico VS Code extension works too: open `firmware/` and build all targets.

### Flashing

Run `.\flash.ps1` from `firmware/` in PowerShell. It goes through `units.csv` in order and names the next unit. Hold BOOTSEL, plug that board in, and the script copies the right UF2 onto it. Unplug, label the board, repeat. `.\flash.ps1 smith` flashes just one unit.

A board that already runs this firmware can be reflashed without the BOOTSEL button: hold both keys while plugging it in until the OLED says "Flash mode".

### Tests on the PC

`sh firmware/test/run.sh` checks the key logic (bit order, overlapping presses, hold to clear) and the USB keycodes, and compares the keymap with [docs/keymap.csv](docs/keymap.csv), the same file used for the base plate table. It needs a host `gcc` (e.g. Strawberry Perl's, or MSYS2).

## Repository layout

```
0b-board/
├── firmware/     # Pico SDK C project
├── hardware/     # KiCad 10 schematic + PCB, and the JLCPCB files in production/
├── enclosure/    # Fusion model, base plate and feet files, engraving generator
├── docs/         # Keymap, test checklist, schematic PDF and board images
└── README.md
```

## Roadmap

- [x] Concept and design decisions
- [x] Schematic (KiCad)
- [x] Firmware: keys + HID → OLED → LEDs → personalisation
- [x] Breadboard test: keys, screen and typing
- [ ] LED test, and the rest of the [checklist](docs/testing.md)
- [x] PCB layout
- [x] Order the v1.0 boards (10)
- [ ] Check the first board: footprints, LED alignment, keycap shine-through, OLED fit
- [ ] TPU feet: test print
- [x] Base plate and engraving design
- [ ] Base plate quotes and order
- [ ] Assemble, flash and personalise 10 units
- [ ] Gift them 🎁

## Credits

Inspired by Ryan Wise's [Binary Keyboard](https://ryanwise.me/projects/binary-keyboard/) ([GitHub](https://github.com/leobeosab/binarykeyboard)). This is a ground-up redesign with a Pico on the board itself, hot-swap RGB keys, an aluminium enclosure and per-unit personalisation.

The idea of control codes and buffered modifiers comes from Aidan Glickman's [binary-keyboard](https://github.com/AidanGlickman/binary-keyboard). The keymap and firmware here are our own.

## License

MIT, see [LICENSE](LICENSE).
