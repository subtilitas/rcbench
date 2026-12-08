/**
 * @file
 * @brief The UART decoder over edges.
 *
 * See la_uart.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "la_uart.h"

#include <string.h>

/** @brief Waiting for a fall: a start bit. */
#define PHASE_IDLE 0u
/** @brief Sampling a byte's bits. */
#define PHASE_BYTE 1u
/** @brief After a framing error or a low start: waiting for high. */
#define PHASE_HIGH 2u
/** @brief The stop bit's number: start 0, data 1 to 8, stop 9. */
#define BIT_STOP 9u

void la_uart_init(la_uart_t *u, uint32_t baud, uint32_t stamp_hz,
                  uint8_t level)
{
    memset(u, 0, sizeof(*u));
    u->bit_q16 = baud == 0u ? 0u : ((uint64_t)stamp_hz << 16) / baud;
    u->level   = level != 0u ? 1u : 0u;
    u->phase   = u->level != 0u ? (uint8_t)PHASE_IDLE : (uint8_t)PHASE_HIGH;
}

/**
 * @brief The stamp of bit @p k's middle.
 *
 * @param u  The decoder.
 * @param k  The bit, 0 to 9.
 * @return   The stamp.
 */
static uint32_t sample_at(const la_uart_t *u, uint32_t k)
{
    const uint64_t off = ((2u * (uint64_t)k + 1u) * u->bit_q16) >> 17;
    return u->start + (uint32_t)off;
}

la_uart_res_t la_uart_until(la_uart_t *u, uint32_t now, la_uart_byte_t *out)
{
    while (u->phase == PHASE_BYTE) {
        const uint32_t at = sample_at(u, u->next);
        if ((int32_t)(at - now) >= 0) {
            return LA_UART_NONE;
        }
        /* Bit 0, the start bit, is low at its middle: a rise before it
         * ended the byte in la_uart_edge(). */
        if (u->next > 0u && u->next < BIT_STOP) {
            u->shift |= (uint16_t)((uint16_t)u->level << (u->next - 1u));
        } else if (u->next == BIT_STOP) {
            out->value = (uint8_t)u->shift;
            out->start = u->start;
            out->index = u->index;
            out->end   = at;
            if (u->level == 0u) {
                u->framing++;
                u->phase = (uint8_t)PHASE_HIGH;
                return LA_UART_FRAMING;
            }
            u->bytes++;
            u->phase = (uint8_t)PHASE_IDLE;
            return LA_UART_BYTE;
        }
        u->next++;
    }
    return LA_UART_NONE;
}

la_uart_res_t la_uart_edge(la_uart_t *u, uint8_t level, uint32_t stamp,
                           uint32_t index, la_uart_byte_t *out)
{
    /* A sample at the edge's own stamp reads the level before it: the
     * samples up to and with @p stamp. */
    const la_uart_res_t r = la_uart_until(u, stamp + 1u, out);
    const uint8_t lv = level != 0u ? 1u : 0u;
    if (lv == u->level) {
        return r;
    }
    u->level = lv;
    if (u->phase == PHASE_BYTE && u->next == 0u && lv != 0u) {
        /* A rise before the start bit's middle: not a start bit. */
        u->glitches++;
        u->phase = (uint8_t)PHASE_IDLE;
    } else if (u->phase == PHASE_IDLE && lv == 0u) {
        u->phase = (uint8_t)PHASE_BYTE;
        u->start = stamp;
        u->index = index;
        u->next  = 0u;
        u->shift = 0u;
    } else if (u->phase == PHASE_HIGH && lv != 0u) {
        u->phase = (uint8_t)PHASE_IDLE;
    }
    return r;
}
