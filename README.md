# Makrokeyboard
Open Source Makrokeyboard based on Atmega32U4
![Image Makrokeyboard wide](/Bilder/Bild1.png)

## Code

The Code for the Makrokeyboard was written for the Arduino IDE, which supports the Atmega32U4 as Arduino Leonardo/Pro Micro. For uploading "Arduino Leonardo" or "Arduino (Pro) Micro" should be selected as Board. The COM Port selector will show the Atmega32U4 as well.
Hint: If your Chip wasn't flashed with a bootloader you have to do that first. This requires soldering a ISP Connector and flashing via (for example) Arduino ISP. [Tutorial from Leon Anavi](https://www.youtube.com/watch?v=ToMrxnRNHM4)

### Alternative: QMK/Vial firmware

[Software/QMK](Software/QMK/README.md) contains a QMK firmware that lets you remap the keys with [Vial](https://get.vial.today) without reflashing. It also supports an optional OLED display. The guide (in German) covers flashing via USB and ISP.

![Image Makrokeyboard close](/Bilder/Bild2.jpg)

## Parts

Following Parts are required:

- 1x USB-C-Connector
- 2x 5k1 Resistor 0805
- 1x FSMD050R
- 1x 0R Resistor
- 21x SK6812 rear mounted addressable LED
- 20x Diodes 0805
- 20x Keyboard Switches
- 1x 16MHz Quarz
- 1x Atmega32U4 TQFP44
- 6x 100nF 1206
- 2x 1uF 1206
- 2x 22pF 1206
- 21x 10k Resistor 0603
- 3x 22R 1206

![Image Makrokeyboard top](/Bilder/Bild3.JPG)

Created by [Linze99](https://www.twitch.tv/linze99)
