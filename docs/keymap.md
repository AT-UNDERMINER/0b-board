# 0b-board keymap

This is the full list of what each 8-bit value types. [keymap.csv](keymap.csv) lists all 256 values (unused ones have an empty key) and is the reference for both the firmware and the base plate engraving.

## Rules

- Enter 8 bits, most significant bit first. `01100001` is `a`.
- **First bit `0` means real ASCII** (0–127). Printable characters, the standard control keys and the ASCII Ctrl shortcuts all match a normal ASCII table.
- **First bit `1` means a special key** (128–255): modifiers, arrows, navigation and F-keys.
- Any value not listed is unused. The OLED shows "no key", the LEDs flash, and nothing is sent.
- Keystrokes assume a **US keyboard layout** on the computer.

### Modifiers

- Typing a modifier sends nothing yet. It waits, shown on the OLED (e.g. `Ctrl+`), and is applied to the next key.
- Several modifiers can be stacked: `10000000` then `10000001` then `01110100` sends Ctrl+Shift+t.
- Typing the same modifier again cancels it.
- Waiting modifiers are cleared after a key is sent, by the 15-second timeout, or by holding both keys.

### Patterns worth knowing

- Lowercase letters are uppercase + 32: only the third bit changes (`A` = `01000001`, `a` = `01100001`).
- Digits are `0011` followed by the digit in binary (`5` = `00110101`).
- Ctrl shortcuts are the letter's position in the alphabet (`C` is the 3rd letter, so Ctrl+C = `00000011`).
- F-keys are `1010` followed by the F number (`F5` = `10100101`).
- Modifiers are `10000` followed by their index, in the same order USB uses.

## Tables

### Letters

| Binary | Dec | Hex | Key |
|---|---|---|---|
| `01000001` | 65 | 0x41 | `A` |
| `01000010` | 66 | 0x42 | `B` |
| `01000011` | 67 | 0x43 | `C` |
| `01000100` | 68 | 0x44 | `D` |
| `01000101` | 69 | 0x45 | `E` |
| `01000110` | 70 | 0x46 | `F` |
| `01000111` | 71 | 0x47 | `G` |
| `01001000` | 72 | 0x48 | `H` |
| `01001001` | 73 | 0x49 | `I` |
| `01001010` | 74 | 0x4A | `J` |
| `01001011` | 75 | 0x4B | `K` |
| `01001100` | 76 | 0x4C | `L` |
| `01001101` | 77 | 0x4D | `M` |
| `01001110` | 78 | 0x4E | `N` |
| `01001111` | 79 | 0x4F | `O` |
| `01010000` | 80 | 0x50 | `P` |
| `01010001` | 81 | 0x51 | `Q` |
| `01010010` | 82 | 0x52 | `R` |
| `01010011` | 83 | 0x53 | `S` |
| `01010100` | 84 | 0x54 | `T` |
| `01010101` | 85 | 0x55 | `U` |
| `01010110` | 86 | 0x56 | `V` |
| `01010111` | 87 | 0x57 | `W` |
| `01011000` | 88 | 0x58 | `X` |
| `01011001` | 89 | 0x59 | `Y` |
| `01011010` | 90 | 0x5A | `Z` |
| `01100001` | 97 | 0x61 | `a` |
| `01100010` | 98 | 0x62 | `b` |
| `01100011` | 99 | 0x63 | `c` |
| `01100100` | 100 | 0x64 | `d` |
| `01100101` | 101 | 0x65 | `e` |
| `01100110` | 102 | 0x66 | `f` |
| `01100111` | 103 | 0x67 | `g` |
| `01101000` | 104 | 0x68 | `h` |
| `01101001` | 105 | 0x69 | `i` |
| `01101010` | 106 | 0x6A | `j` |
| `01101011` | 107 | 0x6B | `k` |
| `01101100` | 108 | 0x6C | `l` |
| `01101101` | 109 | 0x6D | `m` |
| `01101110` | 110 | 0x6E | `n` |
| `01101111` | 111 | 0x6F | `o` |
| `01110000` | 112 | 0x70 | `p` |
| `01110001` | 113 | 0x71 | `q` |
| `01110010` | 114 | 0x72 | `r` |
| `01110011` | 115 | 0x73 | `s` |
| `01110100` | 116 | 0x74 | `t` |
| `01110101` | 117 | 0x75 | `u` |
| `01110110` | 118 | 0x76 | `v` |
| `01110111` | 119 | 0x77 | `w` |
| `01111000` | 120 | 0x78 | `x` |
| `01111001` | 121 | 0x79 | `y` |
| `01111010` | 122 | 0x7A | `z` |

### Digits

| Binary | Dec | Hex | Key |
|---|---|---|---|
| `00110000` | 48 | 0x30 | `0` |
| `00110001` | 49 | 0x31 | `1` |
| `00110010` | 50 | 0x32 | `2` |
| `00110011` | 51 | 0x33 | `3` |
| `00110100` | 52 | 0x34 | `4` |
| `00110101` | 53 | 0x35 | `5` |
| `00110110` | 54 | 0x36 | `6` |
| `00110111` | 55 | 0x37 | `7` |
| `00111000` | 56 | 0x38 | `8` |
| `00111001` | 57 | 0x39 | `9` |

### Space and symbols

| Binary | Dec | Hex | Key |
|---|---|---|---|
| `00100000` | 32 | 0x20 | Space |
| `00100001` | 33 | 0x21 | `!` |
| `00100010` | 34 | 0x22 | `"` |
| `00100011` | 35 | 0x23 | `#` |
| `00100100` | 36 | 0x24 | `$` |
| `00100101` | 37 | 0x25 | `%` |
| `00100110` | 38 | 0x26 | `&` |
| `00100111` | 39 | 0x27 | `'` |
| `00101000` | 40 | 0x28 | `(` |
| `00101001` | 41 | 0x29 | `)` |
| `00101010` | 42 | 0x2A | `*` |
| `00101011` | 43 | 0x2B | `+` |
| `00101100` | 44 | 0x2C | `,` |
| `00101101` | 45 | 0x2D | `-` |
| `00101110` | 46 | 0x2E | `.` |
| `00101111` | 47 | 0x2F | `/` |
| `00111010` | 58 | 0x3A | `:` |
| `00111011` | 59 | 0x3B | `;` |
| `00111100` | 60 | 0x3C | `<` |
| `00111101` | 61 | 0x3D | `=` |
| `00111110` | 62 | 0x3E | `>` |
| `00111111` | 63 | 0x3F | `?` |
| `01000000` | 64 | 0x40 | `@` |
| `01011011` | 91 | 0x5B | `[` |
| `01011100` | 92 | 0x5C | `\` |
| `01011101` | 93 | 0x5D | `]` |
| `01011110` | 94 | 0x5E | `^` |
| `01011111` | 95 | 0x5F | `_` |
| `01100000` | 96 | 0x60 | `` ` `` |
| `01111011` | 123 | 0x7B | `{` |
| `01111100` | 124 | 0x7C | `\|` |
| `01111101` | 125 | 0x7D | `}` |
| `01111110` | 126 | 0x7E | `~` |

### Control keys

Standard ASCII control codes. 10 (line feed) and 13 (carriage return) both send Enter.

| Binary | Dec | Hex | Key |
|---|---|---|---|
| `00001000` | 8 | 0x08 | Backspace |
| `00001001` | 9 | 0x09 | Tab |
| `00001010` | 10 | 0x0A | Enter |
| `00001101` | 13 | 0x0D | Enter |
| `00011011` | 27 | 0x1B | Esc |
| `01111111` | 127 | 0x7F | Delete |

### Ctrl shortcuts

In ASCII, codes 1–26 are Ctrl+A to Ctrl+Z. The codes already used by Backspace, Tab and Enter (8, 9, 10, 13) are not shortcuts; for Ctrl+H, I, J or M use the Left Ctrl modifier first.

| Binary | Dec | Hex | Key |
|---|---|---|---|
| `00000001` | 1 | 0x01 | Ctrl+A |
| `00000010` | 2 | 0x02 | Ctrl+B |
| `00000011` | 3 | 0x03 | Ctrl+C |
| `00000100` | 4 | 0x04 | Ctrl+D |
| `00000101` | 5 | 0x05 | Ctrl+E |
| `00000110` | 6 | 0x06 | Ctrl+F |
| `00000111` | 7 | 0x07 | Ctrl+G |
| `00001011` | 11 | 0x0B | Ctrl+K |
| `00001100` | 12 | 0x0C | Ctrl+L |
| `00001110` | 14 | 0x0E | Ctrl+N |
| `00001111` | 15 | 0x0F | Ctrl+O |
| `00010000` | 16 | 0x10 | Ctrl+P |
| `00010001` | 17 | 0x11 | Ctrl+Q |
| `00010010` | 18 | 0x12 | Ctrl+R |
| `00010011` | 19 | 0x13 | Ctrl+S |
| `00010100` | 20 | 0x14 | Ctrl+T |
| `00010101` | 21 | 0x15 | Ctrl+U |
| `00010110` | 22 | 0x16 | Ctrl+V |
| `00010111` | 23 | 0x17 | Ctrl+W |
| `00011000` | 24 | 0x18 | Ctrl+X |
| `00011001` | 25 | 0x19 | Ctrl+Y |
| `00011010` | 26 | 0x1A | Ctrl+Z |

### Modifiers

Typed before a key and applied to it. See *Modifiers* above.

| Binary | Dec | Hex | Key |
|---|---|---|---|
| `10000000` | 128 | 0x80 | Left Ctrl |
| `10000001` | 129 | 0x81 | Left Shift |
| `10000010` | 130 | 0x82 | Left Alt |
| `10000011` | 131 | 0x83 | Left Win/Cmd |
| `10000100` | 132 | 0x84 | Right Ctrl |
| `10000101` | 133 | 0x85 | Right Shift |
| `10000110` | 134 | 0x86 | Right Alt |
| `10000111` | 135 | 0x87 | Right Win/Cmd |

### Navigation

| Binary | Dec | Hex | Key |
|---|---|---|---|
| `10001000` | 136 | 0x88 | Up |
| `10001001` | 137 | 0x89 | Down |
| `10001010` | 138 | 0x8A | Left |
| `10001011` | 139 | 0x8B | Right |
| `10001100` | 140 | 0x8C | Home |
| `10001101` | 141 | 0x8D | End |
| `10001110` | 142 | 0x8E | Page Up |
| `10001111` | 143 | 0x8F | Page Down |
| `10010000` | 144 | 0x90 | Insert |
| `10010001` | 145 | 0x91 | Caps Lock |
| `10010010` | 146 | 0x92 | Print Screen |

### Function keys

The last four bits are the F-key number.

| Binary | Dec | Hex | Key |
|---|---|---|---|
| `10100001` | 161 | 0xA1 | F1 |
| `10100010` | 162 | 0xA2 | F2 |
| `10100011` | 163 | 0xA3 | F3 |
| `10100100` | 164 | 0xA4 | F4 |
| `10100101` | 165 | 0xA5 | F5 |
| `10100110` | 166 | 0xA6 | F6 |
| `10100111` | 167 | 0xA7 | F7 |
| `10101000` | 168 | 0xA8 | F8 |
| `10101001` | 169 | 0xA9 | F9 |
| `10101010` | 170 | 0xAA | F10 |
| `10101011` | 171 | 0xAB | F11 |
| `10101100` | 172 | 0xAC | F12 |
