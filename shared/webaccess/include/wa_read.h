/**
 * @file wa_read.h
 * @brief One read of an HTTP (hypertext transfer protocol) body, held to a
 *        time limit however the bytes arrive.
 *
 * The panel's client, esp_http_client, reads on towards the bytes asked for
 * as long as some arrive within its wait, and starts that wait again with
 * each of them.  On a connection that trickles, one call would last many
 * times the limit and see no stop.  Here the wait shrinks: it is set before
 * a call and after every piece the client hands over within one
 * (wa_read_piece()), to what the limit leaves, WA_READ_SLICE_MS at most,
 * and to 0 once the limit has passed or the job is stopped.  With a wait of
 * 0 the client returns what it holds.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_WA_READ_H
#define RCBENCH_WA_READ_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The longest single wait, ms: a stop is seen within it. */
#define WA_READ_SLICE_MS 1000u

/** @brief wa_read_io_t.read()'s answer: nothing arrived in the wait. */
#define WA_READ_AGAIN  (-2)
/** @brief wa_read_io_t.read()'s and wa_read_run()'s answer: broke off. */
#define WA_READ_FAILED (-1)

/** @brief The client, as wa_read_run() reads it. */
typedef struct {
    /** @brief Whether the job is to end; asked before every wait. */
    bool     (*stopped)(void *ctx);
    /** @brief Milliseconds; wraps at 2^32. */
    uint32_t (*now_ms)(void *ctx);
    /** @brief The client's wait for the next bytes, in ms; 0 is none. */
    void     (*set_wait)(void *ctx, uint32_t ms);
    /** @brief Up to @p n bytes: how many, 0 at the body's end,
     *         WA_READ_AGAIN or WA_READ_FAILED. */
    int32_t  (*read)(void *ctx, uint8_t *dst, uint32_t n);
    void      *ctx;  /**< passed to each function */
} wa_read_io_t;

/** @brief A read under way. */
typedef struct {
    const wa_read_io_t *io;  /**< the client         */
    uint32_t start_ms;       /**< when it began      */
    uint32_t limit_ms;       /**< how long it may last */
} wa_read_t;

/**
 * @brief The client's next wait.
 * @param r the read
 * @return ms: what the limit leaves, WA_READ_SLICE_MS at most; 0 once the
 *         limit has passed or the job is stopped
 */
uint32_t wa_read_wait(const wa_read_t *r);

/**
 * @brief The client handed over a piece and may read on: its wait is set
 *        again.
 * @param r the read
 */
void wa_read_piece(const wa_read_t *r);

/**
 * @brief Read up to @p n body bytes within @p limit_ms.
 * @param r        the read, filled here, for wa_read_piece() while it runs
 * @param io       the client
 * @param dst      receives the bytes
 * @param n        the most bytes to read
 * @param limit_ms the longest the call lasts, ms
 * @return the bytes read, also those of a read the limit or a stop cut
 *         short; 0 at the body's end; WA_READ_FAILED for a broken
 *         connection, and for the limit or a stop with no byte read
 */
int32_t wa_read_run(wa_read_t *r, const wa_read_io_t *io, uint8_t *dst,
                    uint32_t n, uint32_t limit_ms);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_WA_READ_H */
