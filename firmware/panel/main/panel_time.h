/**
 * @file panel_time.h
 * @brief The panel's clock.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#include "esp_timer.h"

/**
 * @brief Milliseconds since boot, from the microsecond timer.
 * @return the time in ms, truncated to 32 bits; wraps every 49.7 days
 */
static inline uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}
