# Market data service

[Public API](include/market_service.h) · [Worker](market_service.c) · [HTTPS](market_http.c) · [Parser](market_parse.c) · [Tests](../../../tests/m1/market_parse_test.c)

Enable `CONFIG_ES3C28P_MARKET_DATA` with Wi-Fi settings. Board initialization starts a worker. It waits for the station to obtain an IP and for the system clock to reach at least January 2024. The Wi-Fi service starts SNTP on the first IP event. HTTPS requests use the ESP certificate bundle and an 8-second client timeout.

| Digikala resource | Output | Schedule |
|---|---|---|
| [Prices](https://api.digikala.com/wealth/v1/prices/) | gold18 and silver999 in toman per gram | First connection, then every 60 seconds by default |
| [Daily gold chart](https://api.digikala.com/wealth/v1/prices/chart/daily/?asset_type=gold18) | Up to 40 normalized samples from 0 to 100 | First connection, then roughly every 15 minutes |

The worker checks connectivity and the poll setting once per loop with a one-second delay. Network calls add latency. Reconnecting requests both resources again. **Settings → Update Rate** changes the price interval in 15-second steps between 15 and 600 seconds.

The core copies `market_service_status()` into the diagnostic snapshot. Home shows placeholders before the first valid price pair. A successful parse sets `MARKET_OK` and records uptime seconds. A failed price fetch after success sets `MARKET_STALE` and retains the previous numbers. Disconnecting alone does not clear prices or mark them stale. The display can therefore show old quotes. Chart failures also preserve the previous graph.

If Wi-Fi has an address but the log waits for SNTP, check DNS and access to pool.ntp.org. For HTTP failures, inspect the response status and captured byte count. A successful HTTP status alone does not establish that the parser recognized both prices. Check for `HTTPS prices received and parsed` and rerun the parser tests if the upstream format changes.
