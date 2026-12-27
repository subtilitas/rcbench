/**
 * @file
 * @brief FreeRTOS's mutex calls panel_snap.h makes: one task, nothing waits.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include <stddef.h>
#include "freertos/FreeRTOS.h"
typedef void *SemaphoreHandle_t;
#define portMAX_DELAY 0xFFFFFFFFu
static inline BaseType_t xSemaphoreTake(SemaphoreHandle_t s, TickType_t wait)
{
    (void)s;
    (void)wait;
    return pdTRUE;
}
/** @brief A test's own: what another task does the moment a mutex is given
 *         back.  Absent in a test that has none. */
__attribute__((weak)) void panel_stub_given(void);
static inline BaseType_t xSemaphoreGive(SemaphoreHandle_t s)
{
    (void)s;
    if (panel_stub_given != NULL) {
        panel_stub_given();
    }
    return pdTRUE;
}
