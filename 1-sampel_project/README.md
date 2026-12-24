# ES3C28P sample projects

## What ships on the board?

LCDWiki documents a project called `2.8inch_ESP32-S3_LVGL` using **ESP-IDF 5.4.1 and LVGL 8.4.0**. See the [vendor instructions](LCDWiki-ESP-IDF-Demo.pdf), pages 3 and 5–6. The [LCDWiki product page](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display#Data_pack_download) links the data pack containing the example under `1-示例程序_Demo/ESP32-IDF`.

The vendor also supplies Arduino and MicroPython examples. I could not verify a GitHub repository for the exact factory firmware or establish which framework was used for the image on this particular board. Preserve a flash backup before replacing the shipped demo.

## Community repositories

Each folder is an independent Git clone. The revisions below identify the initial checkouts.

| Start here for | Local folder | GitHub and revision | What to expect |
|---|---|---|---|
| Touchscreen user interface | [esp-brookesia-es3c28p](esp-brookesia-es3c28p/) | [espirimenti](https://github.com/espirimenti/esp-brookesia-es3c28p) · `e3e5b09` | Experimental ESP-IDF project with LVGL 9.2, SquareLine and the ESP-Brookesia submodule. Requires IDF 5.5 or later according to its manifest. |
| LCD, touch and audio initialization | [esp32_s3_es3c28p](esp32_s3_es3c28p/) | [ngttai](https://github.com/ngttai/esp32_s3_es3c28p) · `4f86e96` | Reusable ESP-IDF board support component for IDF 5.4+. Read [the driver source](esp32_s3_es3c28p/src/esp32_s3_es3c28p.c). It needs a host application. |
| Audio and networking | [esp32_s3_es3c28p_intercom](esp32_s3_es3c28p_intercom/) | [agran](https://github.com/agran/esp32_s3_es3c28p_intercom) · `c2861be` | ESP-IDF intercom with a touchscreen, microphone, speaker and echo cancellation. Includes its own board support component. |
| Camera viewer and peripheral tests | [ES3C28P_test](ES3C28P_test/) | [rslwong](https://github.com/rslwong/ES3C28P_test) · `65ec752` | [Camera viewer](ES3C28P_test/ES3C28P_cam_idf/) uses ESP-IDF. The [graphics and touch demo](ES3C28P_test/ES3C28P_demo/) and other sketches use Arduino. |

## Building with the installed SDK

**Verified on this PC** — The camera viewer compiled with ESP-IDF v6.1.1 for ESP32-S3 using the supplied example settings. The test binary is at `%USERPROFILE%\.espressif\cam-s3-check\build\ES3C28P_cam.bin`. The other projects have not been built here. No firmware was flashed or tested on hardware.

Open [ESP-IDF.cmd](../ESP-IDF.cmd) from the workspace root. Choose a project directory before building. The following commands build the camera viewer with placeholder settings. A compatible Tapo MJPEG stream and local configuration are required to view video.

```powershell
Set-Location .\1-sampel_project\ES3C28P_test\ES3C28P_cam_idf
if (-not (Test-Path .\main\secrets.h)) {
    Copy-Item .\main\secrets.h.example .\main\secrets.h
}
idf.py -DIDF_TARGET=esp32s3 build
```

Keep credentials local. Git ignores the camera project's `main/secrets.h`. The [system setup guide](../0-docs/system-requierment/readme.md) covers the installed toolchain and USB connection.
