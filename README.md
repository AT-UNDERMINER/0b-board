# 0b-board

A two-key binary keyboard. Type one bit at a time on a **1** key and a **0** key. After the eighth bit, the matching ASCII character is sent to the computer as a normal USB keypress.

Built as a thank-you gift for my university lecturers. I'm making 10 units, each one personalised for a lecturer.

> **Status:** 🟡 Planning / design. No hardware has been ordered yet.

---

## How it works

1. Press **1** or **0** to enter a bit (MSB first).
2. The OLED shows the bits entered so far, plus a live preview of the character they'll produce.
3. On the 8th bit, the byte is sent over USB HID as a keystroke, e.g. `01100001` → `a`.
4. The RGB LED under each key gives feedback: a flash when a bit is registered, and a different colour when a character is sent.
5. Hold both keys to clear the current byte (and any waiting modifiers) and start again.
6. A half-typed byte clears itself after 15 seconds with no key presses (`BYTE_TIMEOUT_MS` in the firmware).
7. After twice that time with no key presses (30 seconds), the OLED dims to protect it from burn-in. The next key press wakes it.

It shows up as a standard USB keyboard, so it needs no drivers. Keystrokes assume the computer uses a **US keyboard layout**. On other layouts, letters and numbers still work, but a few symbols (such as `@ " # \ |`) come out as different characters.

## Keymap

Values starting with `0` (0–127) are real ASCII. Values starting with `1` (128–255) are special keys: modifiers (Ctrl, Shift, Alt, Win), arrows, Home/End/Page Up/Page Down and F1–F12. ASCII control codes do what ASCII says: `00001101` is Enter, `00001000` is Backspace, and `00000011` (Ctrl+C) copies.

The full table is in [docs/keymap.md](docs/keymap.md). [docs/keymap.csv](docs/keymap.csv) has all 256 values and is the source for the lookup table engraved on the base plate.

## Hardware

| Part | Choice | Notes |
|---|---|---|
| MCU | Raspberry Pi Pico (RP2040) | Soldered flat on its castellated pads, on the underside of the PCB |
| Display | 0.91" 128×32 SSD1306 OLED, I2C, white | Check the module's pin order before finalising the footprint (GND, VCC, SCL, SDA on the MakerFocus module) |
| Switches | 2× MX-style switches | In hot-swap sockets |
| Sockets | 2× Kailh MX hot-swap sockets | |
| Key lighting | 2× SK6812MINI-E (reverse-mount RGB) | Shines up through the PCB into the switch's LED window |
| Level shifter | 74AHCT1G125 | Shifts the 3.3 V data signal up to 5 V for the LEDs |
| Keycaps | 2× shine-through "1" / "0" (or translucent blanks) | |
| PCB | Custom, designed in KiCad | Matte black with ENIG finish. Forms the top face of the device |

### Pin map

| Function | Pico pin | GPIO | Notes |
|---|---|---|---|
| OLED SDA | 6 | GP4 | I2C0 |
| OLED SCL | 7 | GP5 | I2C0 |
| OLED VCC | 36 | 3V3 | |
| Key "1" | 19 | GP14 | Switch to GND, internal pull-up |
| Key "0" | 20 | GP15 | Switch to GND, internal pull-up |
| Debug UART TX | 1 | GP0 | UART0 to a test point, since USB is used by HID |
| LED data | 21 | GP16 | → 74AHCT1G125 → 330 Ω → LED "1" DIN → DOUT → LED "0" DIN |
| LED + shifter power | 40 | VBUS (5 V) | |
| Ground | 3, 8, 13, 18, 23, 28, 33, 38 | GND | |

### Schematic notes

- 100 nF decoupling capacitor at each LED and at the level shifter, plus a 10 µF bulk capacitor on the 5 V rail.
- Keys are wired to GND using the internal pull-ups, so a pressed key reads low.
- Two LEDs draw under 120 mA even at full white, well within what VBUS can supply.
- The USB port sits at the board edge.

## Enclosure

A sandwich build:

```
  [ keycaps ]
  [ PCB (top face): switches, OLED ]
  [ standoffs ]
  [ anodised aluminium base plate, laser cut + engraved ]
  [ silicone feet ]
```

The PCB is identical for every unit. Each base plate is laser-engraved for its lecturer, and carries a binary lookup table generated from [docs/keymap.csv](docs/keymap.csv).

## Personalisation

Each unit is personalised without changing the PCB:

- **Base plate engraving:** the lecturer's name, a thank-you line, and the same message in binary.
- **OLED boot screen:** shows the lecturer's name. Set per unit at build time.
- **LED colour scheme:** a different scheme for each unit.

## Firmware

Written in **C with the Raspberry Pi Pico SDK**. It's the platform I was taught C on, so it fits the gift.

- [x] Debounced keys, bit entry, both-keys clear, byte timeout
- [x] USB boot keyboard via TinyUSB, with the [keymap](docs/keymap.md), waiting modifiers and Caps Lock correction
- [x] One firmware image per unit from a local `units.csv`
- [ ] SSD1306 OLED over `hardware/i2c`: bits, preview, boot screen, dimming
- [ ] SK6812 LEDs through PIO, with a colour scheme per unit

Timings are `#define`s at the top of [firmware/main.c](firmware/main.c): `BYTE_TIMEOUT_MS`, `CLEAR_HOLD_MS` and `DEBOUNCE_MS`. Debug output goes to UART0 (GP0, 115200 baud), because USB is used by the keyboard.

### Per-unit builds

Each board is a line in a unit list: an id, the owner's name for the boot screen, and optionally the name the computer shows for the keyboard (default `0b-board`, set by `DEFAULT_USB_NAME` in `CMakeLists.txt`).

The repo only has [firmware/units.example.csv](firmware/units.example.csv). Copy it to `firmware/units.csv` and put the real boards there. `units.csv` is git-ignored, so names never get committed. The build and the flash script use `units.csv` when it exists, otherwise the example. After creating or editing `units.csv`, re-run the CMake configure step. One build makes a UF2 for every line:

```bash
cd firmware
cmake -B build -G Ninja
cmake --build build      # build/0b-board-<id>.uf2 for each unit
```

The Raspberry Pi Pico VS Code extension works too: open `firmware/` and build all targets.

### USB IDs

The keyboard uses TinyUSB's test IDs (`0xCafe:0x0b0b`) until Raspberry Pi allocates a product ID under their vendor ID `0x2E8A` (apply through the form linked from [raspberrypi/usb-pid](https://github.com/raspberrypi/usb-pid)). Then set `USB_VID` and `USB_PID` at the top of `firmware/CMakeLists.txt`, or pass them when configuring:

```bash
cmake -B build -G Ninja -DUSB_VID=0x2E8A -DUSB_PID=0x1xxx
```

### Flashing

Run `.\flash.ps1` from `firmware/` in PowerShell. It goes through `units.csv` in order and names the next unit. Hold BOOTSEL, plug that board in, and the script copies the right UF2 onto it. Unplug, label the board, repeat. `.\flash.ps1 smith` flashes just one unit.

### Keymap check

`sh firmware/test/run.sh` compiles the keymap on your PC and checks it against [docs/keymap.csv](docs/keymap.csv), the same file used for the base plate table. It needs a host `gcc` (e.g. Strawberry Perl's, or MSYS2).

## Repository layout

```
0b-board/
├── firmware/     # Pico SDK C project
├── hardware/     # KiCad schematic + PCB
├── enclosure/    # (planned) Base plate DXF/STEP, engraving artwork
├── docs/         # Keymap (and later photos, build notes)
└── README.md
```

## Roadmap

- [x] Concept and design decisions
- [ ] Schematic (KiCad)
- [ ] PCB layout
- [ ] Prototype run (5 boards): check footprints, LED alignment, keycap shine-through, OLED fit
- [ ] Firmware: keys + HID → OLED → LEDs → personalisation
- [ ] Base plate design, quotes for cutting, anodising and engraving
- [ ] Final run (10–15 boards)
- [ ] Assemble, flash and personalise 10 units
- [ ] Gift them 🎁

## Credits

Inspired by Ryan Wise's [Binary Keyboard](https://ryanwise.me/projects/binary-keyboard/) ([GitHub](https://github.com/leobeosab/binarykeyboard)). This is a ground-up redesign with a Pico on the board itself, hot-swap RGB keys, an aluminium enclosure and per-unit personalisation.

The idea of control codes and buffered modifiers comes from Aidan Glickman's [binary-keyboard](https://github.com/AidanGlickman/binary-keyboard). The keymap and firmware here are our own.

## License

MIT, see [LICENSE](LICENSE).
