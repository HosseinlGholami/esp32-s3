#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#include "param_diag.h"
#ifdef __cplusplus
extern "C" {
#endif

// Hardware-facing services, called by the core from DIAGNOSTICS_STATE.
typedef enum { DIAG_RECORD, DIAG_PLAY, DIAG_CLEAR, DIAG_TONE } diag_command_t;
void diagnostics_init(param_diag_t *snapshot);
void diagnostics_sample(param_diag_t *snapshot);
esp_err_t diagnostics_audio(diag_command_t command);

#ifdef __cplusplus
}
#endif
