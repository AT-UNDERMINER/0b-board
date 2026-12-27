// Accented letters for names on the boot screen, built from the 5x7 font.
#pragma once

#include <stdint.h>

typedef struct {
    uint8_t column[5];  // as in font5x7, but only two rows high
    uint8_t below;      // 1: under the letter, 0: over it
} accent_t;

enum { ACUTE, GRAVE, CIRCUMFLEX, CARON, TILDE, DIAERESIS, RING, MACRON,
       DOT, DOUBLE_ACUTE, CEDILLA, OGONEK, PLAIN };

static const accent_t accents[] = {
    [ACUTE]        = { { 0, 0, 2, 1, 0 }, 0 },
    [GRAVE]        = { { 0, 1, 2, 0, 0 }, 0 },
    [CIRCUMFLEX]   = { { 0, 2, 1, 2, 0 }, 0 },
    [CARON]        = { { 0, 1, 2, 1, 0 }, 0 },  // also used for the breve
    [TILDE]        = { { 2, 1, 1, 2, 1 }, 0 },
    [DIAERESIS]    = { { 0, 2, 0, 2, 0 }, 0 },
    [RING]         = { { 0, 3, 3, 3, 0 }, 0 },
    [MACRON]       = { { 0, 2, 2, 2, 0 }, 0 },
    [DOT]          = { { 0, 0, 2, 0, 0 }, 0 },
    [DOUBLE_ACUTE] = { { 0, 2, 1, 2, 1 }, 0 },
    [CEDILLA]      = { { 0, 2, 3, 0, 0 }, 1 },  // also used for the comma below
    [OGONEK]       = { { 0, 0, 0, 3, 2 }, 1 },
    [PLAIN]        = { { 0 }, 0 },
};

static const struct { uint16_t code; char base; uint8_t accent; } accented[] = {
    // Latin-1
    { 0xC0, 'A', GRAVE }, { 0xC1, 'A', ACUTE }, { 0xC2, 'A', CIRCUMFLEX }, { 0xC3, 'A', TILDE },
    { 0xC4, 'A', DIAERESIS }, { 0xC5, 'A', RING }, { 0xC7, 'C', CEDILLA }, { 0xC8, 'E', GRAVE },
    { 0xC9, 'E', ACUTE }, { 0xCA, 'E', CIRCUMFLEX }, { 0xCB, 'E', DIAERESIS }, { 0xCC, 'I', GRAVE },
    { 0xCD, 'I', ACUTE }, { 0xCE, 'I', CIRCUMFLEX }, { 0xCF, 'I', DIAERESIS }, { 0xD1, 'N', TILDE },
    { 0xD2, 'O', GRAVE }, { 0xD3, 'O', ACUTE }, { 0xD4, 'O', CIRCUMFLEX }, { 0xD5, 'O', TILDE },
    { 0xD6, 'O', DIAERESIS }, { 0xD9, 'U', GRAVE }, { 0xDA, 'U', ACUTE }, { 0xDB, 'U', CIRCUMFLEX },
    { 0xDC, 'U', DIAERESIS }, { 0xDD, 'Y', ACUTE },
    { 0xE0, 'a', GRAVE }, { 0xE1, 'a', ACUTE }, { 0xE2, 'a', CIRCUMFLEX }, { 0xE3, 'a', TILDE },
    { 0xE4, 'a', DIAERESIS }, { 0xE5, 'a', RING }, { 0xE7, 'c', CEDILLA }, { 0xE8, 'e', GRAVE },
    { 0xE9, 'e', ACUTE }, { 0xEA, 'e', CIRCUMFLEX }, { 0xEB, 'e', DIAERESIS }, { 0xEC, 'i', GRAVE },
    { 0xED, 'i', ACUTE }, { 0xEE, 'i', CIRCUMFLEX }, { 0xEF, 'i', DIAERESIS }, { 0xF1, 'n', TILDE },
    { 0xF2, 'o', GRAVE }, { 0xF3, 'o', ACUTE }, { 0xF4, 'o', CIRCUMFLEX }, { 0xF5, 'o', TILDE },
    { 0xF6, 'o', DIAERESIS }, { 0xF9, 'u', GRAVE }, { 0xFA, 'u', ACUTE }, { 0xFB, 'u', CIRCUMFLEX },
    { 0xFC, 'u', DIAERESIS }, { 0xFD, 'y', ACUTE }, { 0xFF, 'y', DIAERESIS },
    // Common Central European, Turkish, Baltic and Maori letters
    { 0x100, 'A', MACRON }, { 0x101, 'a', MACRON }, { 0x102, 'A', CARON }, { 0x103, 'a', CARON },
    { 0x104, 'A', OGONEK }, { 0x105, 'a', OGONEK }, { 0x106, 'C', ACUTE }, { 0x107, 'c', ACUTE },
    { 0x10C, 'C', CARON }, { 0x10D, 'c', CARON }, { 0x10E, 'D', CARON }, { 0x112, 'E', MACRON },
    { 0x113, 'e', MACRON }, { 0x116, 'E', DOT }, { 0x117, 'e', DOT }, { 0x118, 'E', OGONEK },
    { 0x119, 'e', OGONEK }, { 0x11A, 'E', CARON }, { 0x11B, 'e', CARON }, { 0x11E, 'G', CARON },
    { 0x11F, 'g', CARON }, { 0x12A, 'I', MACRON }, { 0x12B, 'i', MACRON }, { 0x130, 'I', DOT },
    { 0x143, 'N', ACUTE }, { 0x144, 'n', ACUTE }, { 0x147, 'N', CARON }, { 0x148, 'n', CARON },
    { 0x14C, 'O', MACRON }, { 0x14D, 'o', MACRON }, { 0x150, 'O', DOUBLE_ACUTE },
    { 0x151, 'o', DOUBLE_ACUTE }, { 0x158, 'R', CARON }, { 0x159, 'r', CARON }, { 0x15A, 'S', ACUTE },
    { 0x15B, 's', ACUTE }, { 0x15E, 'S', CEDILLA }, { 0x15F, 's', CEDILLA }, { 0x160, 'S', CARON },
    { 0x161, 's', CARON }, { 0x164, 'T', CARON }, { 0x16A, 'U', MACRON }, { 0x16B, 'u', MACRON },
    { 0x16E, 'U', RING }, { 0x16F, 'u', RING }, { 0x170, 'U', DOUBLE_ACUTE },
    { 0x171, 'u', DOUBLE_ACUTE }, { 0x179, 'Z', ACUTE }, { 0x17A, 'z', ACUTE }, { 0x17B, 'Z', DOT },
    { 0x17C, 'z', DOT }, { 0x17D, 'Z', CARON }, { 0x17E, 'z', CARON }, { 0x218, 'S', CEDILLA },
    { 0x219, 's', CEDILLA }, { 0x21A, 'T', CEDILLA }, { 0x21B, 't', CEDILLA },
    // Punctuation that word processors swap in
    { 0x2018, '\'', PLAIN }, { 0x2019, '\'', PLAIN }, { 0x2010, '-', PLAIN }, { 0x2013, '-', PLAIN },
};

// Letters that aren't a plain letter plus an accent
static const struct { uint16_t code; uint8_t column[5]; } special_letters[] = {
    { 0xC6,  { 0x7E, 0x09, 0x7F, 0x49, 0x49 } },  // AE
    { 0xD8,  { 0x7E, 0x51, 0x49, 0x45, 0x3F } },  // O with stroke
    { 0xDF,  { 0x7E, 0x01, 0x49, 0x55, 0x22 } },  // sharp s
    { 0xE6,  { 0x20, 0x54, 0x7C, 0x54, 0x58 } },  // ae
    { 0xF8,  { 0x78, 0x64, 0x54, 0x4C, 0x3C } },  // o with stroke
    { 0x110, { 0x7F, 0x49, 0x49, 0x22, 0x1C } },  // D with stroke
    { 0x111, { 0x38, 0x44, 0x46, 0x4A, 0x7F } },  // d with stroke
    { 0x131, { 0x00, 0x44, 0x7C, 0x40, 0x00 } },  // dotless i
    { 0x141, { 0x7F, 0x48, 0x44, 0x40, 0x40 } },  // L with stroke
    { 0x142, { 0x00, 0x51, 0x7F, 0x44, 0x00 } },  // l with stroke
};
