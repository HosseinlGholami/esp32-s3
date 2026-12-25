#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

// Initialize after core_fsm_init. Poll from the same task as the core.
void front_user_init(void);
void front_user_poll(void);

#ifdef __cplusplus
}
#endif
