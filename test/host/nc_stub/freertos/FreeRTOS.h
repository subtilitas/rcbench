/**
 * @file
 * @brief A stand-in for ESP-IDF, as far as test_nc_glue needs it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include <stdint.h>
typedef uint32_t TickType_t;
#define portMAX_DELAY 0xFFFFFFFFu
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define pdTRUE 1
#define configASSERT(x) ((void)(x))
