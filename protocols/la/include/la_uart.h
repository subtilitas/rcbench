/**
 * @file
 * @brief A UART (universal asynchronous receiver-transmitter) decoder over
 *        the edges of one line: 8N1, idle high, least significant bit
 *        first, with the bit time from the baud rate and the stamps' clock.
 *
 * The decoder sees the line only at its edges.  A falling edge in idle is
 * a start bit.  The bits are sampled in their middle, at start + (k + 0.5)
 * bit times for k = 0 (start) to 9 (stop), with the level after the last
 * edge before that time.  An edge at a sample's own stamp counts after it:
 * the sample reads the level before the edge.
 *
 * - A start bit that is high at its middle, or a rise before its middle,
 *   is a glitch: the decoder is idle again and the next fall starts a byte.
 * - A stop bit that is low is a framing error.  The byte is dropped and
 *   the decoder waits for the line to go high before the next start bit.
 *
 * The bit time is kept in 1/65,536 stamp ticks, so 1us stamps at 115,200
 * baud (8.68 ticks a bit) place the stop bit's middle within 1 tick.  The
 * baud error it tolerates is the one of any 8N1 receiver that samples in
 * the middle: the stop bit's sample, 9.5 bits after the start, has to stay
 * inside the stop bit.  A sender off by 3% decodes.  At 6% the stop bit's
 * sample falls into data bit 7 (a slow sender), or data bit 7's sample
 * into the stop bit (a fast sender).
 *
 * Stamps wrap at 2^32; a byte takes less than 2^31 ticks.
 *
 * Pure C, no SDK (software development kit).  Host-tested in test_la_trig.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LA_UART_H
#define RCBENCH_LA_UART_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a step of the decoder gave. */
typedef enum {
    LA_UART_NONE    = 0, /**< no byte ended */
    LA_UART_BYTE    = 1, /**< a byte with a high stop bit */
    LA_UART_FRAMING = 2, /**< a byte with a low stop bit, dropped */
} la_uart_res_t;

/** @brief A byte that ended. */
typedef struct {
    uint8_t  value;  /**< its 8 data bits */
    uint32_t start;  /**< the stamp of its start bit's fall */
    uint32_t index;  /**< the event of that fall */
    uint32_t end;    /**< the stamp of its stop bit's middle */
} la_uart_byte_t;

/** @brief The decoder. */
typedef struct {
    uint64_t bit_q16;  /**< stamp ticks a bit, times 65,536 */
    uint8_t  level;    /**< the line after the last edge */
    uint8_t  phase;    /**< idle, in a byte, or waiting for high */
    uint8_t  next;     /**< the next bit to sample, 0 to 9 */
    uint16_t shift;    /**< the data bits so far */
    uint32_t start;    /**< the start bit's stamp */
    uint32_t index;    /**< the start bit's event */
    uint32_t bytes;    /**< bytes decoded */
    uint32_t framing;  /**< framing errors */
    uint32_t glitches; /**< start bits that were not */
} la_uart_t;

/**
 * @brief A decoder for @p baud over stamps of @p stamp_hz, with the line
 *        at @p level.
 *
 * A line that starts low is taken as in a byte or a break: the decoder
 * waits for it to go high.
 *
 * @param u         The decoder.
 * @param baud      Bits a second, above 0.
 * @param stamp_hz  The stamps' clock, ticks a second.
 * @param level     The line at the start: 0 or 1.
 */
void la_uart_init(la_uart_t *u, uint32_t baud, uint32_t stamp_hz,
                  uint8_t level);

/**
 * @brief Samples due before @p now, without an edge: the caller's clock
 *        moved on and the line stayed as it was.
 *
 * @param u    The decoder.
 * @param now  The stamp the line is known to have held its level up to.
 * @param out  The byte that ended, when the result is not LA_UART_NONE.
 * @return     What ended.
 */
la_uart_res_t la_uart_until(la_uart_t *u, uint32_t now, la_uart_byte_t *out);

/**
 * @brief An edge of the line: the samples before it, then the new level.
 *
 * At most one byte ends per call: every byte starts at a fall.  A step at
 * the line's present level is not an edge and resolves the samples due
 * before @p stamp only.
 *
 * @param u      The decoder.
 * @param level  The line after the edge: 0 or 1.
 * @param stamp  The edge's stamp.
 * @param index  The edge's event, for the byte's @c index.
 * @param out    The byte that ended, when the result is not LA_UART_NONE.
 * @return       What ended.
 */
la_uart_res_t la_uart_edge(la_uart_t *u, uint8_t level, uint32_t stamp,
                           uint32_t index, la_uart_byte_t *out);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_UART_H */
