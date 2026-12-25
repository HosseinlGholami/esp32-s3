# ES3C28P hardware reference

For firmware development, see the [ESP-IDF setup and build instructions](system-requierment/readme.md).

The [component guide](../components/README.md) covers the hardware drivers, [persistent parameters](../components/service/param/README.md) and [USB diagnostic commands](../components/service/diagnostics/README.md).

## UI Designer

Run `.\2-tools\UI-designer\start.ps1` from the repository root to open the [Flask UI Designer](../2-tools/UI-designer/README.md). Arrange widgets on the 240 × 320 screen, bind parameters and assign button events. **Generate C** writes the [layout](../components/service/ui/generated/layout.c) and [editable design](../components/service/ui/generated/design.json) directly into `components/service/ui/generated/`. To display the generated screens, enable **ES3C28P → Use UI Designer screens** in `idf.py menuconfig` and rebuild.

See the [five editable device screens](../3-front-end/README.md) for page shortcuts, the save workflow and hardware behavior.

For the complete firmware workflow, see the [project guide](../readme.md), [Wi-Fi setup](../components/service/wifi/README.md), [market service](../components/service/market/README.md) and [UI Scenarios](../2-tools/UI-scenarios/README.md).

## Hardware reference

The **ES3C28P** is the 2.8-inch capacitive-touch version of the LCDWiki ESP32-S3 display board. The shared manuals also cover the ES3N28P, which omits touch. Use the **ES3C28P** drawings for enclosure design.

Start with the [schematic](hw-doc/2.8inch_ESP32-S3_Display_Schematic.pdf), [GPIO worksheet](hw-doc/GPIO.xlsx) or [dimension drawing](hw-doc/ES3C28P_Size.pdf). All files below are local copies from the [LCDWiki product page](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display).

## Board at a glance

| Component | Specification |
|---|---|
| Processor | ESP32-S3R8, dual-core Xtensa LX7, up to 240 MHz |
| Memory | 16 MB external flash and 8 MB octal PSRAM |
| Wireless | 2.4 GHz Wi-Fi and Bluetooth LE |
| Display | ILI9341V, 240 × 320 IPS, four-wire SPI, RGB565 |
| Active display area | 43.20 × 57.60 mm |
| Touch | FT6336G capacitive controller, I²C address `0x38` (7-bit) |
| Board with touch | 50 × 86 × 10.6 mm |
| Power | 5 V USB-C or one 3.7 V lithium-polymer cell |

## First power-up

1. Leave the battery disconnected and connect a USB-C data cable to your computer. Check the factory demo before flashing firmware.
2. If the board does not enter download mode automatically, hold **BOOT**, press and release **RESET**, then release **BOOT**.
3. For a first display test, initialize the ILI9341V, drive GPIO45 high and draw solid red, green and blue screens. The LCD shares the board reset line. Use `-1` for LCD reset in libraries that use this value for no dedicated reset GPIO.
4. Scan I²C with SDA on GPIO16 and SCL on GPIO15. Look for `0x38` and check touch coordinates at all four corners after setting screen rotation.

## GPIO map

Numbers are ESP32-S3 GPIO numbers. Signal directions are from the processor's perspective. Use the schematic for physical connector order.

| Function | GPIO assignments | Notes |
|---|---|---|
| LCD SPI | CS 10, MOSI 11, SCLK 12, MISO 13 | CS active low |
| LCD control | D/C 46, backlight 45 | D/C low for commands, high for data. Backlight active high |
| Shared I²C | SDA 16, SCL 15 | Touch, ES8311 codec and external I²C socket share the bus |
| Touch | INT 17, RESET 18 | Both active low |
| microSD | CLK 38, CMD 40, D0 39, D1 41, D2 48, D3 47 | Four-bit SDMMC |
| Audio clocks | MCLK 4, BCLK 5, LRCLK 7 | I²S |
| Audio data | DIN 6, DOUT 8 | Microphone input and playback output |
| Speaker amplifier | Enable 1 | Low enables audio, high mutes it |
| RGB LED | Data 42 | Single-wire addressable LED |
| Battery | ADC 9 | Voltage divider input |
| Expansion | 2, 3, 14, 21 | GPIO3 is a strapping pin. Check reset levels before adding external pulls |
| UART0 | TX 43, RX 44 | Use 3.3 V logic |
| Native USB | D− 19, D+ 20 | Keep available for USB programming |
| Buttons | BOOT 0, RESET on EN | RESET also resets the display |

The battery and speaker sockets both have **two pins at 1.25 mm pitch**. Check the board labels and battery polarity before plugging in a cell. LCDWiki lists approximately 290 mA charging current. Verify the cell supports this rate. The expansion, UART and I²C sockets use four pins at 1.25 mm pitch.

## Document index

| Purpose | Local files |
|---|---|
| Board | [Specification v1.0](hw-doc/ES3C28P_ES2N28P_Specification_V1.0.pdf) · [Quick start](hw-doc/2.8inch_IPS_ESP32-S3_ES3C28P_ES3N28P_Quick_Start_Manual.pdf) · [User manual](hw-doc/2.8inch_IPS_ESP32-S3_ES3C28P_ES3N28P_User_Manual.pdf) |
| Mechanical and PCB design | [STEP model ZIP](hw-doc/ES3C28P_3D.zip) · [Altium symbol and footprint ZIP](hw-doc/2.8inch_IPS_ESP32-S3_Display_AD-library.zip) |
| Processor | [ESP32-S3 datasheet](hw-doc/esp32-s3_datasheet_en.pdf) |
| Display and touch | [LCD panel](hw-doc/QD2833-Specifications-A.pdf) · [ILI9341V](hw-doc/ILI9341V_DataSheet.pdf) · [FT6336G](hw-doc/D-FT6336G-DataSheet-V1.0.pdf) |
| Power | [TP4054 charger](hw-doc/TP4054.PDF) · [ME6217 regulator](hw-doc/ME6217_LDO.pdf) |
| Audio | [ES8311 codec](hw-doc/ES8311_DS.pdf) · [MEMS microphone](hw-doc/MEMS_MIC_LMA2718B381-OA7.PDF) · [FM8002E amplifier reference](hw-doc/FM8002E.pdf) |

**Amplifier identification** — The schematic labels the amplifier SC8002B, while LCDWiki links an FM8002E datasheet. Check the marking on your board before relying on amplifier ratings or selecting a replacement.
