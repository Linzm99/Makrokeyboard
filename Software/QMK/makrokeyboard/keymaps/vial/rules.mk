VIA_ENABLE = yes
VIAL_ENABLE = yes
VIALRGB_ENABLE = yes
LTO_ENABLE = yes

# Flash sparen (ATmega32U4: 28 KB nutzbar)
QMK_SETTINGS = no
CAPS_WORD_ENABLE = no
LAYER_LOCK_ENABLE = no
REPEAT_KEY_ENABLE = no
SPACE_CADET_ENABLE = no
GRAVE_ESC_ENABLE = no
MAGIC_ENABLE = no

# OLED 128x32 (SSD1306) an X7, siehe makrokeyboard.c
OLED_ENABLE = yes
OLED_TRANSPORT = custom
SRC += display.c
# QMKs leere Platzhalter für "custom" haben kein return, sie werden in makrokeyboard.c ersetzt
OPT_DEFS += -Wno-error=return-type

# Platz für die Anzeige schaffen
KEY_OVERRIDE_ENABLE = no
