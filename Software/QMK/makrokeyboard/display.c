// SPDX-License-Identifier: GPL-2.0-or-later
// Anzeige auf dem OLED (128x32).
//
// Ebenennamen: Text der Vial-Makros M12 (Ebene 0) bis M15 (Ebene 3)
// Ansicht:     Vial, Reiter "Layout", Auswahl "Display"
#include "quantum.h"
#include "via.h"
#include "dynamic_keymap.h"
#include "oled_driver.h"

#define NAME_MACRO 12 // erstes Makro, das als Ebenenname dient
#define NAME_LEN 10
#define TEXT_COLS 16 // Textspalten links neben dem Mini-Keyboard
#define MAP_X 98     // linke Kante des Mini-Keyboards

enum { VIEW_STATUS, VIEW_LAYER, VIEW_OFF };

extern const unsigned char font[] PROGMEM;

static uint8_t  view;
static uint16_t last_key;
static bool     redraw = true;

void via_set_layout_options_kb(uint32_t value) {
    view   = value & 3;
    redraw = true;
}

bool process_record_kb(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed) {
        last_key = keycode;
        redraw   = true;
    }
    return process_record_user(keycode, record);
}

// ---------------------------------------------------------------- Text

static char    line[TEXT_COLS + 1];
static uint8_t line_len;

static void put(char c) {
    if (c && line_len < TEXT_COLS) line[line_len++] = c;
}

static void put_P(const char *s) {
    char c;
    while ((c = pgm_read_byte(s++))) put(c);
}

static void put_num(uint8_t n) {
    if (n > 9) put('0' + n / 10);
    put('0' + n % 10);
}

static void flush_line(uint8_t row) {
    while (line_len < TEXT_COLS) line[line_len++] = ' ';
    line_len = 0;
    oled_set_cursor(0, row);
    oled_write(line, false);
}

// Je 5 Zeichen, kürzere Namen sind mit Nullen aufgefüllt
static const char names_28[][5] PROGMEM = {"Enter", "Esc", "Bksp", "Tab", "Space", "-", "=", "[", "]", "\\", "#", ";", "'", "`", ",", ".", "/", "Caps"};
static const char names_46[][5] PROGMEM = {"Druck", "Roll", "Pause", "Einfg", "Pos1", "BildH", "Entf", "Ende", "BildR", "Re", "Li", "Ab", "Auf", "Num"};
static const char names_A8[][5] PROGMEM = {"Stumm", "Vol+", "Vol-", "Next", "Prev", "Stop", "Play"};

static void put_name(const char *s) {
    for (uint8_t i = 0; i < 5; i++) put(pgm_read_byte(s + i));
}

static void put_key(uint16_t code) {
    uint8_t k = code;
    if (!code) return;
    if (code >= QK_MOMENTARY && code <= QK_MOMENTARY_MAX) {
        put_P(PSTR("Ebene "));
        put_num(k & 0x1F);
        return;
    }
    if (code >= QK_MACRO && code <= QK_MACRO_MAX) {
        put('M');
        put_num(k & 0x7F);
        return;
    }
    if (code <= QK_MODS_MAX) {
        uint8_t m = code >> 8;
        if (m & 1) put_P(PSTR("Strg+"));
        if (m & 2) put_P(PSTR("Shift+"));
        if (m & 4) put_P(PSTR("Alt+"));
        if (m & 8) put_P(PSTR("Win+"));
    }
    if (code <= QK_LAYER_TAP_MAX) { // auch Mod-Tap und Layer-Tap: Tipp-Taste zeigen
        if (k >= KC_A && k <= KC_Z) return put('A' + k - KC_A);
        if (k >= KC_1 && k <= KC_0) return put(k == KC_0 ? '0' : '1' + k - KC_1);
        if (k >= KC_ENTER && k <= KC_CAPS_LOCK) return put_name(names_28[k - KC_ENTER]);
        if (k >= KC_PRINT_SCREEN && k <= KC_NUM_LOCK) return put_name(names_46[k - KC_PRINT_SCREEN]);
        if (k >= KC_AUDIO_MUTE && k <= KC_MEDIA_PLAY_PAUSE) return put_name(names_A8[k - KC_AUDIO_MUTE]);
        if (k >= KC_F1 && k <= KC_F12) {
            put('F');
            return put_num(k - KC_F1 + 1);
        }
        if (k >= KC_F13 && k <= KC_F24) {
            put('F');
            return put_num(k - KC_F13 + 13);
        }
        if (k >= QK_MOUSE_BUTTON_1 && k <= QK_MOUSE_BUTTON_8) {
            put_P(PSTR("Maus "));
            return put_num(k - QK_MOUSE_BUTTON_1 + 1);
        }
    }
    put_P(PSTR("0x"));
    for (int8_t s = 12; s >= 0; s -= 4) {
        uint8_t d = (code >> s) & 15;
        put(d < 10 ? '0' + d : 'A' - 10 + d);
    }
}

// ------------------------------------------------------------ Ebenenname

// Liest Makro NAME_MACRO + layer. Ist es leer, heißt die Ebene "Ebene N".
static uint8_t read_name(uint8_t layer, char *name) {
    uint8_t  skip = NAME_MACRO + layer, len = 0;
    uint16_t size = dynamic_keymap_macro_get_buffer_size();
    for (uint16_t i = 0; i < size; i++) {
        uint8_t c;
        dynamic_keymap_macro_get_buffer(i, 1, &c);
        if (skip) {
            if (!c) skip--;
        } else if (c < ' ' || c > '~' || len == NAME_LEN) {
            break; // Ende, oder das Makro enthält mehr als Text
        } else {
            name[len++] = c;
        }
    }
    if (!len) {
        memcpy_P(name, PSTR("Ebene "), 6);
        name[6] = '0' + layer;
        len     = 7;
    }
    return len;
}

// Name in vergrößerter Schrift, Platz rundherum wird gelöscht
static void draw_name(const char *name, uint8_t len, uint8_t x0, uint8_t y0, uint8_t width, uint8_t height, uint8_t scale) {
    for (uint8_t x = 0; x < width; x++) {
        uint8_t col = (uint8_t)(x - x0) / scale, bits = 0;
        if (x >= x0 && col < len * 6) bits = pgm_read_byte(&font[(name[col / 6] - ' ') * 6 + col % 6]);
        for (uint8_t y = 0; y < height; y++) {
            uint8_t row = (uint8_t)(y - y0) / scale;
            oled_write_pixel(x, y, y >= y0 && row < 8 && (bits >> row & 1));
        }
    }
}

// --------------------------------------------------------- Mini-Keyboard

static void draw_map(void) {
    for (uint8_t r = 0; r < MATRIX_ROWS; r++) {
        matrix_row_t row = matrix_get_row(r);
        uint16_t     pos = r * OLED_DISPLAY_WIDTH + MAP_X;
        for (uint8_t c = 0; c < MATRIX_COLS; c++, row >>= 1) {
            for (uint8_t i = 0; i < 5; i++) {
                oled_write_raw_byte((row & 1) || i == 0 || i == 4 ? 0x7E : 0x42, pos++);
            }
            pos++;
        }
    }
}

// ---------------------------------------------------------------- Ablauf

bool oled_task_kb(void) {
    static uint8_t  old_layer, old_leds, old_len;
    static char     old_name[NAME_LEN];
    static uint16_t timer;

    uint8_t layer = get_highest_layer(layer_state);
    uint8_t leds  = host_keyboard_led_state().raw;
    bool    full  = false;

    static uint8_t old_view = 0xFF;
    if (view != old_view) {
        old_view = view;
        oled_clear();
        full = true;
    }
    if (view >= VIEW_OFF) return false;

    // Namen nur bei Ebenenwechsel und einmal pro Sekunde lesen (EEPROM)
    if (full || layer != old_layer || timer_elapsed(timer) > 1000) {
        char    name[NAME_LEN];
        uint8_t len = read_name(layer, name);
        timer       = timer_read();
        if (full || len != old_len || memcmp(name, old_name, len)) {
            old_len = len;
            memcpy(old_name, name, len);
            if (view == VIEW_STATUS) {
                draw_name(name, len > 8 ? 8 : len, 0, 0, MAP_X - 2, 16, 2);
            } else {
                uint8_t scale = len <= 5 ? 4 : 2;
                draw_name(name, len, (128 - len * 6 * scale) / 2, 16 - 4 * scale, 128, 32, scale);
            }
        }
    }

    if (view == VIEW_STATUS) {
        draw_map();
        if (full || redraw || layer != old_layer || leds != old_leds) {
            led_t l = {.raw = leds};
            put_key(last_key);
            flush_line(2);
            put_P(PSTR("Ebene "));
            put('0' + layer);
            put_P(l.caps_lock ? PSTR(" CAPS") : PSTR("     "));
            put_P(l.num_lock ? PSTR(" NUM") : PSTR(""));
            flush_line(3);
        }
    }
    redraw    = false;
    old_layer = layer;
    old_leds  = leds;
    return false;
}
