/* A stand-in for ESP-IDF, as far as test_nc_glue needs it.
 * SPDX-License-Identifier: MIT */
#pragma once
#include <stdint.h>
typedef uint32_t TickType_t;
#define portMAX_DELAY 0xFFFFFFFFu
