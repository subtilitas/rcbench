/**
 * @file
 * @brief One file off the card, a piece at a time.
 *
 * The size is taken before the first byte goes, so the response can say how
 * long it is (Content-Length); the file then has to deliver exactly that.
 * A read error, or a file that ends early or runs long -- a card pulled part
 * way -- ends the transfer as failed, and the response is cut off there: a
 * browser reports a download shorter than announced as failed.
 *
 * No piece is larger than the caller's buffer; nothing holds the whole file.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_WA_SEND_H
#define RCBENCH_WA_SEND_H

#include <stdbool.h>
#include <stdint.h>

#include "wa_walk.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Bytes a piece: eight 512-byte card sectors. */
#define WA_SEND_CHUNK 4096u

/** @brief One file on its way out. */
typedef struct {
    const wa_fs_t *fs;     /**< the card */
    void          *file;   /**< the open file */
    uint64_t       size;   /**< announced */
    uint64_t       sent;   /**< bytes handed out */
    bool           failed; /**< a read failed */
} wa_send_t;

/**
 * @brief Open @p path, announced as @p size bytes.
 * @param s     takes the transfer
 * @param fs    the card
 * @param path  the file
 * @param size  the bytes announced
 * @return false when it cannot be opened
 */
bool wa_send_begin(wa_send_t *s, const wa_fs_t *fs, const char *path,
                   uint64_t size);

/**
 * @brief The next piece into @p buf of @p cap bytes.
 * @param s    the transfer
 * @param buf  takes the piece
 * @param cap  bytes of @p buf
 * @return how many, 0 when all @c size bytes have gone, -1 on a failure (the
 *         file is closed either way at the end)
 */
int32_t wa_send_next(wa_send_t *s, uint8_t *buf, uint32_t cap);

/**
 * @brief Close the file; for a transfer given up part way.
 * @param s  the transfer
 */
void wa_send_end(wa_send_t *s);

/*
 * The connection a response goes out on.
 *
 * A piece is offered to put(), which queues what fits and never waits.  When
 * nothing fits, wait() waits for room for at most a slice.  A transfer ends
 * when the receiver closes or the connection fails, when stop() says so,
 * and when the receiver takes nothing for WA_SEND_QUIET_MS: a receiver that
 * stops reading without closing would otherwise hold the server, which
 * answers one request at a time, for as long as it stays.
 */

/** @brief A transfer ends after this long with no byte taken. */
#define WA_SEND_QUIET_MS 30000u
/** @brief The longest wait for room, and so for stop() to be seen. */
#define WA_SEND_SLICE_MS 250u

/** @brief What a wait for room found. */
typedef enum {
    WA_WAIT_READY = 0, /**< room, or something to look at: offer again   */
    WA_WAIT_IDLE,      /**< the slice passed with nothing                 */
    WA_WAIT_GONE,      /**< the receiver closed, or the connection failed */
} wa_wait_t;

/** @brief The connection a response goes out on. */
typedef struct {
    /**
     * @brief Queue up to @p n bytes without waiting: the bytes taken, 0 when
     *        none fit, -1 when the connection failed.
     */
    int32_t   (*put)(void *ctx, const uint8_t *p, uint32_t n);
    /** @brief Wait at most @p ms for room. */
    wa_wait_t (*wait)(void *ctx, uint32_t ms);
    /** @brief True when the transfer is to end now; NULL for never. */
    bool      (*stop)(void *ctx);
    /** @brief Milliseconds; wraps at 2^32. */
    uint32_t  (*now_ms)(void *ctx);
    void      *ctx;   /**< passed to each function */
} wa_sink_t;

/** @brief How a transfer ended. */
typedef enum {
    WA_SEND_DONE = 0,     /**< every byte taken                          */
    WA_SEND_GONE,         /**< the receiver closed, or the connection failed */
    WA_SEND_QUIET,        /**< nothing taken for WA_SEND_QUIET_MS        */
    WA_SEND_STOPPED,      /**< stop() said so                            */
    WA_SEND_READ_FAILED,  /**< the file: a read error, or not its size   */
} wa_send_res_t;

/**
 * @brief All @p n bytes of @p data into @p k.
 * @param k     the connection
 * @param data  the bytes
 * @param n     how many
 * @return how it ended
 */
wa_send_res_t wa_sink_all(const wa_sink_t *k, const void *data, uint32_t n);

/**
 * @brief The rest of the file begun with wa_send_begin() into @p k, a piece
 *        of at most @p cap bytes of @p buf at a time.  The file is closed
 *        whatever the outcome.
 * @param s    the transfer
 * @param buf  room for a piece
 * @param cap  bytes of @p buf
 * @param k    the connection
 * @return how it ended
 */
wa_send_res_t wa_send_run(wa_send_t *s, uint8_t *buf, uint32_t cap,
                          const wa_sink_t *k);

/**
 * @brief A short English name of @p r for the log.
 * @param r  the outcome
 * @return its name
 */
const char *wa_send_res_name(wa_send_res_t r);

/*
 * The body of a request refused before it was read.
 *
 * TCP (Transmission Control Protocol) answers a close with unread bytes
 * with a reset, and a reset makes the receiver drop what it has not read
 * yet, the refusal among it.  So the refusal goes out, the sending side
 * closes, and what the client still sends is read and dropped until the
 * body has ended, the client closes, no byte comes for WA_LINGER_QUIET_MS
 * or WA_LINGER_TOTAL_MS have passed: a client that goes on sending holds
 * the server, which answers one request at a time, for that long at most.
 * 1MiB in WA_LINGER_TOTAL_MS is 105kB/s.
 */

/** @brief A body still arriving is dropped with the connection after this
 *         long. */
#define WA_LINGER_TOTAL_MS 10000u
/** @brief A body ends unread after this long with no byte. */
#define WA_LINGER_QUIET_MS 2000u

/** @brief What get() answers for a slice of WA_SEND_SLICE_MS without a
 *         byte. */
#define WA_GET_IDLE (-1)
/** @brief What get() answers for a connection that failed. */
#define WA_GET_FAILED (-2)

/** @brief The connection a refused request's body arrives on. */
typedef struct {
    /** @brief Up to @p n bytes, waiting one slice at most: the bytes, 0 when
     *         the client closed, WA_GET_IDLE or WA_GET_FAILED. */
    int32_t  (*get)(void *ctx, uint8_t *p, uint32_t n);
    /** @brief True when the wait is to end now; NULL for never. */
    bool     (*stop)(void *ctx);
    /** @brief Milliseconds; wraps at 2^32. */
    uint32_t (*now_ms)(void *ctx);
    void     *ctx;     /**< @brief passed to each of them */
} wa_source_t;

/** @brief How the body of a refused request ended. */
typedef enum {
    WA_LINGER_DONE = 0, /**< read to its end                              */
    WA_LINGER_GONE,     /**< the client closed, or the connection failed  */
    WA_LINGER_QUIET,    /**< no byte for WA_LINGER_QUIET_MS               */
    WA_LINGER_LATE,     /**< still arriving after WA_LINGER_TOTAL_MS      */
    WA_LINGER_STOPPED,  /**< stop() said so                               */
} wa_linger_t;

/**
 * @brief Read and drop the @p left bytes of a body not read.
 * @param s     the connection
 * @param left  the body's bytes, Content-Length
 * @param buf   room for one read
 * @param cap   bytes of @p buf, more than 0
 * @return how it ended
 */
wa_linger_t wa_linger(const wa_source_t *s, uint64_t left, uint8_t *buf,
                      uint32_t cap);

/**
 * @brief A short English name of @p r for the log.
 * @param r  the outcome
 * @return its name
 */
const char *wa_linger_name(wa_linger_t r);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_WA_SEND_H */
