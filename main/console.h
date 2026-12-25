#pragma once
#include <stdbool.h>

// Consume pending USB input without blocking the diagnostics loop.
bool console_init(void);
void console_poll(void);
