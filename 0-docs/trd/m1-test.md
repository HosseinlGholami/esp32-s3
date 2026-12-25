# M1 — ES3C28P hardware diagnostic test

The [diagnostic application](../../main/main.c) runs by default. It requires no network, API key, SD card or voice model. The [hardware transport](../../components/base/board_hw/README.md) owns the shared bus. The [pin map](../../components/base/board_hw/include/board_pins.h) targets the ES3C28P capacitive-touch variant.

### Front end and core verification

The 291,776-byte application (ELF SHA-256 prefix b345f6cb5) was flashed and verified on COM4 at 0x10000. It entered DIAGNOSTICS_STATE with USB enabled. NVS, LCD, bus, touch, mic and speaker returned ESP_OK. The USB tone event measured 0/344/0/343 with status 0. No persisted settings were changed during this test.

The [UI](../../components/logic/front-user/README.md) and [core](../../components/logic/core-fsm/README.md) were tested together on the host with simulated hardware. Physical screen inspection, touch actions, speech intelligibility and sustained operation remain open for this build.

### Separate drivers and parameter verification

The 290,448-byte application (ELF SHA-256 prefix `a8f9e2496`) was verified on COM4. All six startup results reported ESP_OK. The [USB controls](../../components/service/diagnostics/README.md) changed device name to TEST UNIT, volume to 65, microphone mute to 1 and BTC threshold to 450 basis points. A hardware reset preserved all four and restored volatile touch enable to 1. Volume 101 was rejected. The original settings were restored and verified after a second reset. The final tone measurements were 0/295/0/293. Visual LCD inspection and the ten-minute combined test are still pending.

![Host rendering of the diagnostic screen with simulated readings](m1-screen.png)

The image is a **PC rendering** of the firmware UI after simulated taps and recording. The readings are examples. The board starts with zero taps and no recording.

## What has been checked

- The ESP-IDF 6.1.1 workspace build produced the application, bootloader and partition table. The initial M1 application used 253,024 bytes of the 1 MiB app partition.
- The [PC tests](../../tests/m1/run.ps1) exercise the real UI, gesture and audio worker code with simulated screen, task notifications and audio I/O. They check bounds, button edges, swipe cancellation, multitouch, display failure, 100 blocks of recording and playback, cancellation, timeout, read failure and sample-buffer clearing.
- The first hardware log on COM4 reported 16 MiB flash, 8 MiB PSRAM, both I²C devices, 15/15 taps and no touch errors. Audio transfers completed but the user heard no playback. Captured peaks were 115–679 out of 32,768. A successful transfer alone cannot confirm audible output.

### COM4 audio retest

The revised 263,216-byte application (ELF SHA-256 prefix `06e209a7d`) was written at `0x10000` and verified by esptool. The bootloader and partition table were unchanged. The codec returned `0xBF` for DAC volume, the unity setting in the [ES8311 datasheet](../hw-doc/ES8311_DS.pdf). The original `0xA0` setting applied 15.5 dB of attenuation. Recorded clips now use a bounded gain of up to 24× with a peak limit of 8,192 out of 32,768.

The serial command `t` triggered two tones. The first run reported `1kHz mic quiet/drive/quiet/drive: 0/375/0/376, status=0`. The response matched both bursts. These numbers alone cannot establish speech intelligibility. The tone test uses the microphone for two seconds and discards each block. It is available when the application is idle. Clear a pending clip before starting another test.

## Reproduce the checks

From the project root in PowerShell, with host GCC on PATH, run the following. The host checks and the build do not write to the board.

```powershell
.\tests\m1\run.ps1
. .\0-docs\system-requierment\activate.ps1
idf.py build
python -m serial.tools.list_ports -v
```

In VS Code, Ctrl+Shift+B performs the firmware build. The switch is under **menuconfig → ES3C28P → Run M1 peripheral diagnostics at boot**. Disabling it leaves an empty application until the product mode is implemented.

## First hardware session

1. Check the board label, speaker connector and amplifier marking against the [hardware notes](../readme.md). Use USB power and a data cable. Identify the board's actual COM port by comparing the list before and after connecting. Keep unrelated serial devices out of the test.
2. Before replacing the demo, preserve the factory image if needed. Keep the backup private and outside Git. Verify the chip, flash capacity, readback and recovery options for this unit before writing. If the device has flash protection or an unexpected layout, stop and review the recovery path.
3. **Flashing replaces the installed firmware.** Once ready, use `idf.py -p COM7 flash monitor` in the activated shell, replacing COM7 with the verified port. Use the complete build, including bootloader and partition table. The application binary alone is not a full flash image.
4. Cold boot. Check the USB log for reset reason, physical flash size, initialized PSRAM, free internal memory, I²C devices at `0x38` and `0x18`, and initialization results. The screen should show a white perimeter and red, green, blue, white and black patches from left to right. SPI success alone cannot establish that the LCD displays correctly.
5. Tap each numbered target three times. Each valid release fills one mark. At 15/15 all targets are complete. Check the raw and mapped coordinates against the physical positions. Drag across Record and release to verify that a swipe does not start capture.
6. Tap minus and plus beside the center target. Check five-point volume changes and restore the original value. With the device idle, tap **Tone** for two half-second 1 kHz beeps. The microphone measures the tone in alternating quiet and driven intervals. The four logged numbers should rise in both driven intervals. These are relative signal levels, not calibrated sound pressure. Only the levels are logged. Tap **Record**, speak for two seconds and watch the level bar. Tap **Play** within 30 seconds. Check intelligibility. **Clear** cancels capture, stops playback or discards the waiting clip. The application clears the 64,000-byte RAM clip after playback, cancellation, expiry or read failure. It does not write clips to flash or transmit them.
7. Repeat while tapping the screen for ten minutes. The footer shows elapsed boot minutes and touch errors. The serial report every ten seconds includes touch errors, audio state, memory minima and main stack margin. Record audio failures, interruptions and unexpected resets separately. A failed audio session leaves **Audio error** visible until reboot. Exit the monitor with Ctrl+].

Record actual measurements in the [M1 evidence register](development-plan.md). A passing build is only the first check. Complete M1 after a cold boot, all five touch positions, audible playback and the combined test pass.
