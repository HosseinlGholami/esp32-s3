#pragma once
#include <stdbool.h>
#include <stdint.h>

// Volatile scan snapshot. Owned by the core task and never written to NVS.
typedef struct {
    char ssid[33];
    int8_t rssi;
    bool secured;
} wifi_network_t;

typedef struct {
    enum { NETWORK_IDLE, NETWORK_BUSY, NETWORK_READY, NETWORK_ERROR } state;
    unsigned count;
    wifi_network_t entries[24];
} wifi_networks_t;
