#pragma once
#include "FreeRTOS.h"
typedef void (*TaskHandle_t)(void *);
#define xTaskCreate(fn, name, stack, arg, prio, out) ((*(out) = (fn)), pdPASS)
#define xTaskNotify(handle, bits, mode) fake_notify(bits)
void fake_notify(uint32_t bits);
int xTaskNotifyWait(uint32_t enter, uint32_t exit_mask, uint32_t *value, TickType_t ticks);
