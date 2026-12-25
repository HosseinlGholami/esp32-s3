# Wi-Fi connection diagnostics

[Service API](include/wifi_service.h) · [Station driver](wifi_radio.c) · [Host tests](../../../tests/m1/wifi_service_test.c)

The board initializes the parameter store before Wi-Fi. On boot the service reads the effective SSID and password from the parameter registry. NVS values take precedence over firmware defaults. An empty SSID leaves the service idle. The radio configuration uses RAM so the parameter service owns persistence.

On the owner task, the [core](../../logic/core-fsm/core_fsm.c) calls `wifi_service_poll()` every tick. A repeated Save of the active credentials is a no-op. Changing credentials during a connection stops the station. The latest requested configuration is applied after STA_STOP, so an old disconnect cannot cancel the replacement attempt. The deadline for getting an IP is 15 seconds. Failures retry after 5, 10, 20, 40 and then 60 seconds. Clearing the SSID and saving cancels retries.

## Choose a network

1. Swipe left on Home, open **Connection** and tap **Scan** beside SSID.
2. Use **Prev** and **Next** to browse five networks per page. **Scan** refreshes the list. **Back** returns to the form without changing the draft.
3. Tap a network to copy its exact spelling. Selecting a different name or an open network clears the password field. For a protected network, tap the password field, enter the key and tap **Done**.
4. Tap **Save** to persist settings and connect. **Cancel** restores saved Wi-Fi and OTA fields. For hidden networks, type the SSID manually using Shift for uppercase letters.

The ESP32-S3 scans 2.4 GHz. The picker lists up to 24 distinct visible names, strongest first. The lock status indicates whether the AP advertises security. The built-in font covers ASCII. Selecting a row preserves the original name even if a character cannot be rendered. The driver uses WPA2 or stronger for password-protected networks.

The core owns the scan and the connection. Scans wait for an in-progress join, suspend retries during scanning and can run on a connected station. Results stay in RAM. The diagnostic USB command `wifi scan` requests the same scan and logs the count and whether the configured name was present. It does not list nearby names or credentials.

The [Connection design](../../../3-front-end/connection/page.json) defines the `WIFI_SCAN` button. The [renderer](../ui/designed_ui.c) draws the dynamic list. Selection travels through front-user to the core FSM as a row index. Only Save commits the draft.

## Reading the serial log

| Observation | Meaning and next check |
|---|---|
| Starting STA attempt | Boot or Save initiated a connection. |
| No matching AP (201) | Check the exact network name, band, signal and security mode. The service checks visibility once per configured name after this failure. |
| Configured SSID in scan results reports no | Verify the router or hotspot is broadcasting the exact saved spelling within range. Check 2.4 GHz is enabled. |
| Associated, waiting for DHCP | Check the router's DHCP pool if this step times out. |
| Got IPv4 address | The station has a LAN address. Internet access still needs verification. |
| Waiting for SNTP before HTTPS | Check DNS and NTP reachability. Certificate verification stays enabled. |
| HTTPS response status | A response arrived from the market endpoint. Check the status code and subsequent parse result. |

## COM4 test

Firmware `571eb1910` first reported reason 201 with the wrong SSID capitalization. Correcting only the SSID on the board produced association, DHCP and two HTTP 200 responses over HTTPS. The market service parsed prices successfully.

Picker firmware `0767bf5e3` was flashed and verified in OTA slot 0. The board reconnected on attempt one and fetched prices over HTTPS. Two USB-triggered scans each found eight unique names including the configured network. The touchscreen sequence was tested with simulated touch input on the host.

Run `.\tests\m1\run.ps1` from the repository root to exercise the service with a simulated radio and clock.
