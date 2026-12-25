# ES3C28P market monitor

ESP-IDF firmware for the ESP32-S3 board with a 240 × 320 capacitive touchscreen, microphone and speaker. The dashboard displays 18-karat gold and 999 silver prices in toman per gram, a daily gold chart and Wi-Fi status. Hardware diagnostics remain available from Settings.

## Build and flash

Use the [Windows setup guide](0-docs/system-requierment/readme.md) for ESP-IDF 6.1.1 and the [board reference](0-docs/readme.md) for hardware details. Run PowerShell from the repository root.

```powershell
. .\0-docs\system-requierment\activate.ps1
idf.py menuconfig
idf.py build
idf.py -p COM4 flash monitor
```

In **ES3C28P**, enable diagnostics, UI Designer screens, Wi-Fi settings and live gold/silver prices in that order. Save before building. [sdkconfig.ci](sdkconfig.ci) lists the four settings. A clean configuration defaults to diagnostics only. Replace COM4 with your board's port. Exit the monitor with Ctrl+].

The [partition table](partitions.csv) targets 16 MB flash. It reserves NVS at `0x9000`, OTA metadata at `0xf000`, two 4 MiB app slots at `0x20000` and `0x420000`, and 4 MiB for storage. Use a full project flash when migrating from the original single-app layout. Back up valued settings before changing layouts. Routine updates do not require erasing flash.

## First connection

1. Swipe left on Home and tap **Connection → Scan**. Select a 2.4 GHz network.
2. Tap the password field, enter the key with the correct case and tap **Done → Save**. Saved credentials are reused after reboot. Firmware defaults are empty. If upgrading a board that relied on a compiled password, enter it again.
3. Return to Home. Check for an IPv4 address in the serial log followed by `HTTPS prices received and parsed`. If prices stay blank, see [Wi-Fi diagnostics](components/service/wifi/README.md) and [market data](components/service/market/README.md).

**Update Rate** controls price polling. **Diagnostics** tests touch, audio and board health. The OTA fields store configuration only. Firmware download, BTC quotes, threshold alarms and voice commands remain planned. See the [PRD](0-docs/prd/README.md) and [TRD](0-docs/trd/README.md) for the product goals.

## Develop and verify

- [Component map](components/README.md) covers drivers, services and application logic. [Parameters](components/service/param/README.md) defines persistent keys and live data.
- [Device pages](3-front-end/README.md) explains the screen order, touch gestures and layout constraints. Edit pages in [UI Designer](2-tools/UI-designer/README.md) and exercise simulated flows in [UI Scenarios](2-tools/UI-scenarios/README.md).
- [Hardware test procedure](0-docs/trd/m1-test.md) covers peripherals. [COM4 results](components/service/wifi/README.md#com4-test) distinguish live radio testing from simulated touch input.

With GCC on PATH and Flask installed for Python, run the host checks from PowerShell.

```powershell
.\tests\m1\run.ps1
.\tests\param\run.ps1
Push-Location .\2-tools\UI-designer
python -m unittest -v
Pop-Location
```

Keep personal credentials out of defaults, test fixtures, simulated networks and Git. The serial console blocks access to `wifi_pass`. Treat NVS contents and flash backups as sensitive.
