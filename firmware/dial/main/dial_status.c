/**
 * @file
 * @brief The STATUS value a central's read returns: see dial_status.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "dial_status.h"

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/** @brief The value's bytes. */
static uint8_t s_value[DK_LEN_STATUS];
/** @brief Their count. */
static size_t s_len;
/** @brief Guards both between the two cores. */
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;

bool dial_status_put(const uint8_t *pkt, size_t len)
{
    if (len > sizeof s_value) {
        return false;
    }
    taskENTER_CRITICAL(&s_mux);
    memcpy(s_value, pkt, len);
    s_len = len;
    taskEXIT_CRITICAL(&s_mux);
    return true;
}

size_t dial_status_get(uint8_t *out)
{
    taskENTER_CRITICAL(&s_mux);
    const size_t n = s_len;
    memcpy(out, s_value, n);
    taskEXIT_CRITICAL(&s_mux);
    return n;
}
