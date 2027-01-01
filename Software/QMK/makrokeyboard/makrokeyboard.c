// SPDX-License-Identifier: GPL-2.0-or-later
#include "quantum.h"

// An jeder Spalte hängen 100 nF gegen GND und 10k gegen +5V (RC = 1 ms).
// Mit den QMK-Standardzeiten wäre die Spalte beim Lesen der nächsten Reihe
// noch LOW, und eine Taste würde in mehreren Reihen gleichzeitig auslösen.

void matrix_output_select_delay(void) {
    wait_us(40); // Kondensator über Diode und Reihen-Pin entladen
}

void matrix_output_unselect_delay(uint8_t line, bool key_pressed) {
    if (key_pressed) {
        wait_us(1000); // Kondensator über den Pull-up wieder aufladen
    }
}

#ifdef OLED_ENABLE
// Software-I2C für ein SSD1306 am Programmieranschluss X7.
// Die I2C-Hardware (D0/D1) ist durch zwei Tastenreihen belegt.
// Open Drain: LOW = Ausgang, HIGH = Eingang, den Pegel zieht das Display hoch.
#    include "oled_driver.h"
#    include <util/delay.h>

#    define SCL_BIT 1 // B1 = SCK an X7
#    define SDA_BIT 2 // B2 = MOSI an X7

static inline void scl_low(void) { DDRB |= (1 << SCL_BIT); _delay_us(1); }
static inline void scl_high(void) { DDRB &= ~(1 << SCL_BIT); _delay_us(1); }
static inline void sda_low(void) { DDRB |= (1 << SDA_BIT); }
static inline void sda_high(void) { DDRB &= ~(1 << SDA_BIT); }

static void sw_i2c_stop(void) {
    sda_low();
    scl_high();
    sda_high();
    _delay_us(1);
}

static bool sw_i2c_write(uint8_t b) {
    for (uint8_t i = 0; i < 8; i++, b <<= 1) {
        if (b & 0x80) {
            sda_high();
        } else {
            sda_low();
        }
        scl_high();
        scl_low();
    }
    sda_high();
    scl_high();
    bool ack = !(PINB & (1 << SDA_BIT));
    scl_low();
    return ack;
}

static bool sw_i2c_start(void) {
    sda_low();
    _delay_us(1);
    scl_low();
    return sw_i2c_write(OLED_DISPLAY_ADDRESS << 1);
}

void oled_driver_init(void) {
    PORTB &= ~((1 << SCL_BIT) | (1 << SDA_BIT));
    sda_high();
    // 9 Takte und STOP, falls das Display nach einem Reset mitten im Byte hängt
    for (uint8_t i = 0; i < 9; i++) {
        scl_low();
        scl_high();
    }
    scl_low();
    sw_i2c_stop();
    wait_ms(100); // Display nach dem Einschalten hochfahren lassen
}

bool oled_send_cmd(const uint8_t *data, uint16_t size) {
    bool ok = sw_i2c_start();
    while (ok && size--) ok = sw_i2c_write(*data++);
    sw_i2c_stop();
    return ok;
}

bool oled_send_cmd_P(const uint8_t *data, uint16_t size) {
    bool ok = sw_i2c_start();
    while (ok && size--) ok = sw_i2c_write(pgm_read_byte(data++));
    sw_i2c_stop();
    return ok;
}

bool oled_send_data(const uint8_t *data, uint16_t size) {
    bool ok = sw_i2c_start() && sw_i2c_write(0x40);
    while (ok && size--) ok = sw_i2c_write(*data++);
    sw_i2c_stop();
    return ok;
}
#endif
