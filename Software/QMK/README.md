# QMK/Vial-Firmware

Mit dieser Firmware lassen sich die Tasten über [Vial](https://get.vial.today) belegen, ohne neu zu flashen. Optional zeigt ein kleines OLED die aktive Ebene und die gedrückten Tasten an.

| Pfad | Inhalt |
|---|---|
| `makrokeyboard/` | Keyboard-Definition für vial-qmk |
| `makrokeyboard-default.vil` | Standardbelegung (Strg+Shift+F1 bis F20) |
| `firmware/makrokeyboard_vial_oled.hex` | aktuelle Firmware, zum Flashen per USB |
| `firmware/makrokeyboard_vial_oled_mit_bootloader.hex` | dieselbe Firmware mit Arduino-Bootloader, zum Flashen per ISP |
| `firmware/makrokeyboard_vial.hex` | ältere Firmware ohne Display-Unterstützung |

**Welcher Weg zum Flashen?** Startet beim Reset der Bootloader, reicht [USB](#flashen-per-usb). Auf einem Chip ohne Bootloader ist einmalig [ISP](#flashen-per-isp) nötig, danach geht alles per USB.

## Tasten belegen mit Vial

Unter Linux einmalig eine udev-Regel anlegen und das Keyboard danach neu einstecken:

```bash
echo 'KERNEL=="hidraw*", SUBSYSTEM=="hidraw", ATTRS{serial}=="*vial:f64c2b3c*", MODE="0660", TAG+="uaccess"' | sudo tee /etc/udev/rules.d/59-vial.rules
sudo udevadm control --reload && sudo udevadm trigger
```

Dann die Vial-App oder [vial.rocks](https://vial.rocks) in einem Chromium-Browser öffnen.

- **Entsperren:** Verlangt Vial eine Entsperrung, die Tasten oben links und unten rechts halten.
- **Layout laden:** **File → Load saved layout…** ersetzt alle 4 Ebenen und alle Makros. Die eigene Belegung vorher mit **File → Save current layout…** sichern.
- **Ältere `.vil`-Dateien:** Dateien aus Firmware-Ständen ohne Display-Auswahl enthalten `"layout_options": -1`. Damit Vial sie laden kann, den Wert durch `0` ersetzen.

## Display (optional)

![OLED am Makrokeyboard mit Ebenenname und Mini-Keyboard](../../Bilder/Display.jpg)

Unterstützt wird ein OLED mit SSD1306, 128×32 Pixeln und I²C (0,91", Adresse 0x3C), das 5 V verträgt und eigene Pull-up-Widerstände hat. Ohne Display funktioniert die Firmware genauso.

Angeschlossen wird es am Programmieranschluss [X7](#programmieranschluss-x7). Das Keyboard dabei vom USB trennen.

| Display | X7 |
|---|---|
| GND | GND |
| VCC | VDD |
| SCK / SCL | SCK |
| SDA | MOSI |

Die Statusansicht zeigt den Ebenennamen, die zuletzt gedrückte Taste (Bezeichnung nach US-Layout wie in Vial), CAPS/NUM und ein Mini-Keyboard mit den gerade gedrückten Tasten. Nach 60 Sekunden ohne Tastendruck geht das Display aus.

In Vial einstellbar:

- **Ansicht:** Reiter **Layout**, Auswahl **Display**: *Status*, *Nur Ebene* oder *Aus*
- **Ebenennamen:** Reiter **Macros**, Text in M12 (Ebene 0) bis M15 (Ebene 3), ohne Umlaute. *Status* zeigt 8 Zeichen, *Nur Ebene* 10. Ohne Text steht dort „Ebene 0“ usw.

## Flashen per USB

Setzt den Arduino-Bootloader (Caterina) auf dem Chip und `avrdude` auf dem Rechner voraus.

**Achtung:** Ein neuer Build setzt die Vial-Belegung zurück. Vorher in Vial sichern.

1. Im Ordner `Software/QMK` diesen Befehl starten, er wartet auf den Bootloader. Vorher prüfen, dass kein anderes Gerät `/dev/ttyACM0` belegt.
   ```bash
   until [ -w /dev/ttyACM0 ]; do sleep 0.2; done; sleep 0.3
   avrdude -p atmega32u4 -c avr109 -P /dev/ttyACM0 -U flash:w:firmware/makrokeyboard_vial_oled.hex:i
   ```
2. Das Keyboard mit gedrückter Taste **oben links** einstecken. Der Bootloader läuft etwa 8 Sekunden.

Reagiert die Firmware nicht mehr, startet der Bootloader auch, wenn RST und GND an X7 kurz überbrückt werden.

## Flashen per ISP

ISP beschreibt den Chip direkt und braucht keinen Bootloader. Nötig ist das bei einem neuen Chip oder wenn der Bootloader fehlt.

**So erkennt man einen fehlenden Bootloader:** RST und GND an X7 kurz überbrücken und `lsusb` beobachten. Mit Bootloader meldet sich für etwa 8 Sekunden `2341:0036`. Startet sofort wieder die alte Firmware, fehlt er.

### Programmieranschluss X7

Standardbelegung für 6-polige AVR-ISP-Stecker, Raster 2,54 mm. Ansicht von der **Tastenseite**, USB-Kante oben. Von der Chipseite aus sind links und rechts vertauscht.

```
   ───── USB-Kante ─────
     RST  (●)  (●)  GND
     SCK  (●)  (●)  MOSI
    MISO  (●)  (●)  VDD
```

### Verkabeln

Geeignet ist jeder AVR-ISP-Programmer, zum Beispiel USBasp oder ein Arduino mit dem Sketch „ArduinoISP“. Alle sechs Signale werden gleichnamig verbunden. Beim ArduinoISP führt Pin 10 des Arduino an RST.

- **Nur eine Stromquelle:** Entweder versorgt der Programmer das Keyboard über VDD, oder das Keyboard hängt am USB und VDD bleibt frei. Nie beides.
- **Spannung beachten:** Am USB arbeitet das Keyboard mit 5 V. Ein Programmer mit 3,3-V-Pins kann dabei Schaden nehmen. Dann das Keyboard vom USB trennen und mit 3,3 V aus dem Programmer versorgen.
- **Display abklemmen:** Es hängt an SCK und MOSI und kann die Übertragung stören.
- **Kabel anlöten:** Nur eingesteckte Drähte haben oft keinen sicheren Kontakt.

### Flashen

Den passenden Programmer wählen:

```bash
ISP="-c usbasp -B 10"                           # USBasp
ISP="-c stk500v1 -b 19200 -P /dev/ttyACM0"      # Arduino als ISP
```

1. **Verbindung prüfen.** Es muss die Signatur `1e9587` (ATmega32U4) erscheinen:
   ```bash
   avrdude -p atmega32u4 $ISP
   ```
2. **Alte Firmware sichern** (optional):
   ```bash
   avrdude -p atmega32u4 $ISP -U flash:r:backup.hex:i
   ```
3. **Fuses setzen.** Das sind die Werte des Arduino Leonardo für den 16-MHz-Quarz. Falsche Werte können den Chip unzugänglich machen, also genau abtippen:
   ```bash
   avrdude -p atmega32u4 $ISP -U lfuse:w:0xff:m -U hfuse:w:0xd8:m -U efuse:w:0xcb:m
   ```
4. **Firmware und Bootloader schreiben.** Das löscht den Chip vorher:
   ```bash
   avrdude -p atmega32u4 $ISP -U flash:w:firmware/makrokeyboard_vial_oled_mit_bootloader.hex:i
   ```

Danach den Programmer abklemmen und das Keyboard per USB einstecken. Künftige Updates laufen per USB.

### Wenn der Chip nicht antwortet

- Alle sechs Leitungen auf Durchgang prüfen, vor allem MOSI, MISO und SCK. Schon eine unterbrochene Leitung verhindert jede Antwort.
- Prüfen, ob die Zeichnung für die richtige Platinenseite benutzt wurde.
- Langsamer takten, beim USBasp zum Beispiel mit `-B 50`.

## Selbst bauen

Gebaut mit vial-qmk, Commit `dd43959ae5c08d8a28d38a1acf7b04e86b14a344`:

```bash
git clone https://github.com/vial-kb/vial-qmk.git && cd vial-qmk
git checkout dd43959ae5c08d8a28d38a1acf7b04e86b14a344
git submodule update --init lib/lufa lib/printf
cp -r /pfad/zu/Software/QMK/makrokeyboard keyboards/
docker run --rm -u $(id -u):$(id -g) -e HOME=/tmp -v "$PWD":/qmk_firmware -w /qmk_firmware \
  ghcr.io/qmk/qmk_cli:latest make makrokeyboard:vial SKIP_GIT=yes
```

### Technische Hinweise

- **Matrix:** An jeder Spalte hängen 100 nF und 10 kΩ. Mit den QMK-Standardzeiten könnten Tasten in mehreren Reihen gleichzeitig auslösen, deshalb setzt `makrokeyboard.c` längere Wartezeiten.
- **LEDs:** Die Helligkeit ist auf 80 von 255 begrenzt, passend zur 500-mA-Sicherung.
- **Display:** I²C läuft in Software über B1 und B2, weil die Hardware-Pins D0/D1 zur Tastenmatrix gehören. Die Anzeige steht in `display.c`.
- **Speicher:** Es sind noch rund 1,3 KB Flash frei. Key Overrides sind deshalb abgeschaltet.
