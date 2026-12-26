/* FreeRTOS's mutex calls panel_snap.h makes: one task, nothing waits.
 * SPDX-License-Identifier: MIT */
#pragma once
#include "freertos/FreeRTOS.h"
typedef void *SemaphoreHandle_t;
#define portMAX_DELAY 0xFFFFFFFFu
static inline BaseType_t xSemaphoreTake(SemaphoreHandle_t s, TickType_t wait)
{
    (void)s;
    (void)wait;
    return pdTRUE;
}
static inline BaseType_t xSemaphoreGive(SemaphoreHandle_t s)
{
    (void)s;
    return pdTRUE;
}
