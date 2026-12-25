#pragma once
#include <assert.h>
#include <stdbool.h>

// A nonrecursive lock. A callback re-entering while locked fails the test.
typedef bool *SemaphoreHandle_t;
static inline SemaphoreHandle_t xSemaphoreCreateMutex(void)
{
    static bool held;
    return &held;
}
static inline void xSemaphoreTake(SemaphoreHandle_t mutex, unsigned wait)
{
    (void)wait;
    assert(!*mutex);
    *mutex = true;
}
static inline void xSemaphoreGive(SemaphoreHandle_t mutex)
{
    assert(*mutex);
    *mutex = false;
}
