/**
 * @file
 * @brief A stand-in for ESP-IDF, as far as test_nc_glue needs it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include "freertos/FreeRTOS.h"
typedef struct {
    int taken;
} StaticSemaphore_t;
typedef StaticSemaphore_t *SemaphoreHandle_t;
SemaphoreHandle_t xSemaphoreCreateMutexStatic(StaticSemaphore_t *m);
int xSemaphoreTake(SemaphoreHandle_t m, TickType_t wait);
int xSemaphoreGive(SemaphoreHandle_t m);
