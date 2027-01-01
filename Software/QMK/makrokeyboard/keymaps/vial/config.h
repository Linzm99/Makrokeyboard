// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#define VIAL_KEYBOARD_UID {0x66, 0x90, 0x24, 0x3E, 0xF9, 0x00, 0xA3, 0x17}

// Zum Entsperren in Vial: Taste oben links + unten rechts halten
#define VIAL_UNLOCK_COMBO_ROWS {0, 3}
#define VIAL_UNLOCK_COMBO_COLS {0, 4}

#define DYNAMIC_KEYMAP_LAYER_COUNT 4

// Display: nur druckbare ASCII-Zeichen, geht nach 60 s ohne Tastendruck aus
#define OLED_FONT_H "keyboards/makrokeyboard/font_ascii.h"
#define OLED_FONT_START 32
#define OLED_FONT_END 126
#define OLED_BRIGHTNESS 128
#define OLED_TIMEOUT 60000
