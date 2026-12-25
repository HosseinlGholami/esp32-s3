#include "param_diag.h"
#include "freertos/FreeRTOS.h"

static portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
static param_diag_t latest;

void param_diag_publish(const param_diag_t *snapshot)
{
    portENTER_CRITICAL(&guard);
    latest = *snapshot;
    portEXIT_CRITICAL(&guard);
}

param_diag_t param_diag_read(void)
{
    portENTER_CRITICAL(&guard);
    param_diag_t copy = latest;
    portEXIT_CRITICAL(&guard);
    return copy;
}

unsigned param_diag_total(const param_diag_t *snapshot)
{
    unsigned total = 0;
    for (unsigned i = 0; i < DIAG_TARGETS; ++i) total += snapshot->taps[i];
    return total;
}
