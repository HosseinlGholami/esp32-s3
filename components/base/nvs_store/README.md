# NVS storage

[Public API](include/nvs_store.h) · [Implementation](nvs_store.c)

Use `PRIV_REQUIRES nvs_store`. Open a named namespace with `nvs_store_open()`. The caller owns its handle and serializes access. Close the handle with `nvs_store_close()` when finished.

Read and write signed 8-, 16- and 32-bit integers or NUL-terminated strings. String capacity includes the terminator. Each successful write includes a commit. Reads return the ESP-IDF error for missing keys. Initialization errors leave the partition intact.

The [parameter adapter](../../service/param/param_nvs.c) chooses the existing `market_v1` namespace, maps types and retains defaults for missing keys. Keep product keys and defaults in that service.
