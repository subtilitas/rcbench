/**
 * @file la_sr.h
 * @brief A logic analyser (LA) capture as a sigrok session file (`.sr`,
 *        srzip version 2), written front to back through a sink.
 *
 * The archive holds these entries, in this order:
 *
 * | Entry | Content |
 * |---|---|
 * | `version` | `2` |
 * | `metadata` | INI text: `[global]` with `sigrok version`, `[device 1]` with `capturefile=logic-1`, `total probes`, `samplerate`, `total analog=0`, `probe1` to `probeN`, `unitsize=1` |
 * | `logic-1-1`, `logic-1-2`, ... | the samples, 1 byte each; bit k is probe k+1; 4MiB a chunk |
 *
 * `version` and `metadata` are stored.  The chunks go through the caller's
 * compressor (la_sr_comp_t) as raw deflate, or are stored without one.
 * Every entry carries its CRC-32 and sizes in a data descriptor after its
 * bytes (general purpose bit 3), so the archive is written once, front to
 * back, with no seek and no copy of the samples: the ZIP pieces are
 * wa_zip.h's.  la_sr_t holds the records of up to 18 entries, 784 bytes
 * on a 64-bit host; a write takes a 512-byte buffer on the stack.
 *
 * Input comes three ways, in any mix, one sample after the other:
 * - la_sr_samples(): 1 byte a sample, as raw mode with 5 to 8 pins.
 * - la_sr_nibbles(): 4 bits a sample, low nibble first, as raw mode with
 *   1 to 4 pins.
 * - la_sr_edges(): changes of the levels with their timestamps, expanded
 *   to one sample per @c div ticks, as edge mode.
 *
 * A capture holds at most LA_SR_CAP_BYTES samples (64MiB).  A sample past
 * it ends the archive as failed (LA_SR_CAP).  la_sr_edge_divisor() finds
 * the smallest divisor of the tick rate that brings an edge capture under
 * the cap and keeps every edge on a sample of its own.  The cap keeps the
 * archive far below 4GiB, so no entry and no offset needs ZIP64.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_LA_SR_H
#define RCBENCH_LA_SR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Probes a capture can name: one byte a sample. */
#define LA_SR_PROBES_MAX 8u
/** @brief The longest probe name, in bytes, without its terminator. */
#define LA_SR_NAME_MAX 31u
/** @brief Samples a capture holds at most: 64MiB at 1 byte a sample. */
#define LA_SR_CAP_BYTES (64ul * 1024ul * 1024ul)
/** @brief Samples a `logic-1-N` chunk holds: 4MiB. */
#define LA_SR_CHUNK_BYTES (4ul * 1024ul * 1024ul)
/** @brief Chunks a capture at the cap fills: 16. */
#define LA_SR_CHUNKS_MAX (LA_SR_CAP_BYTES / LA_SR_CHUNK_BYTES)
/** @brief Entries an archive holds at most: `version`, `metadata`, the chunks. */
#define LA_SR_ENTRIES_MAX (2u + LA_SR_CHUNKS_MAX)
/** @brief The libsigrok release whose srzip output the metadata follows. */
#define LA_SR_SIGROK_VERSION "0.5.2"

/** @brief How a write failed.  The first failure stays: every later call returns it. */
typedef enum {
    LA_SR_OK = 0,
    LA_SR_ARG,       /**< a bad argument: probes, a name, a rate, a NULL */
    LA_SR_ORDER,     /**< edges out of order or outside the capture      */
    LA_SR_CAP,       /**< more than LA_SR_CAP_BYTES samples              */
    LA_SR_WRITE,     /**< the sink failed                                */
    LA_SR_COMPRESS,  /**< the compressor failed                          */
    LA_SR_CLOSED,    /**< a write after la_sr_close()                    */
} la_sr_err_t;

/**
 * @brief Where the archive's bytes go, in order.
 *
 * @param ctx The sink's own pointer.
 * @param data The bytes.
 * @param n The count, at least 1.
 * @return 0 when all @p n bytes are written; anything else fails the archive.
 */
typedef int (*la_sr_put_fn)(void *ctx, const void *data, size_t n);

/**
 * @brief A raw deflate (RFC 1951) compressor: zlib with a window of -15 on
 *        the host, miniz `tdefl` in the P4 ROM on the panel.
 */
typedef struct {
    /**
     * @brief Start a new stream, one a chunk.
     * @param ctx The compressor's own pointer.
     * @return 0, or anything else to fail the archive.
     */
    int (*begin)(void *ctx);
    /**
     * @brief Compress @p n bytes and hand what comes out to @p put.
     * @param ctx The compressor's own pointer.
     * @param in The bytes; NULL when @p n is 0.
     * @param n The count; 0 with @p last to only end the stream.
     * @param last The stream ends after these bytes: flush and finish it.
     * @param put Where the compressed bytes go.
     * @param put_ctx @p put's pointer.
     * @return 0, or anything else to fail the archive; a nonzero return
     *         of @p put is the compressor's to pass on.
     */
    int (*run)(void *ctx, const uint8_t *in, size_t n, bool last,
               la_sr_put_fn put, void *put_ctx);
    void *ctx;  /**< handed to both */
} la_sr_comp_t;

/** @brief What the metadata says. */
typedef struct {
    uint64_t           samplerate_hz;  /**< samples a second, at least 1     */
    unsigned           probes;         /**< 1 to LA_SR_PROBES_MAX            */
    const char *const *names;          /**< @c probes names, 1 to LA_SR_NAME_MAX
                                            printable ASCII bytes, no `\\`  */
    int64_t            mtime;          /**< the entries' time, seconds since 1970 */
} la_sr_info_t;

/** @brief One change: the levels from tick @c t on. */
typedef struct {
    uint64_t t;      /**< the tick of the change                     */
    uint8_t  level;  /**< the levels after it; bit k is probe k+1    */
} la_sr_edge_t;

/** @brief An edge capture: levels from @c t_start to @c t_end. */
typedef struct {
    uint64_t            tick_hz;  /**< ticks a second                         */
    uint64_t            t_start;  /**< the capture's first tick               */
    uint64_t            t_end;    /**< one past its last tick                 */
    uint8_t             level0;   /**< the levels at @c t_start before any edge */
    const la_sr_edge_t *edge;     /**< @c n edges, strictly rising @c t, each in
                                       [@c t_start, @c t_end)                 */
    size_t              n;        /**< the edges                               */
} la_sr_edges_t;

/** @brief One entry of the archive, for its central directory header. */
typedef struct {
    uint64_t offset;    /**< where its local header starts   */
    uint32_t crc;       /**< CRC-32 of its uncompressed bytes */
    uint32_t csize;     /**< bytes as written                */
    uint32_t usize;     /**< bytes uncompressed              */
    uint16_t method;    /**< WA_ZIP_STORED or WA_ZIP_DEFLATED */
    uint8_t  name_len;  /**< bytes of @c name                 */
    char     name[13];  /**< "logic-1-16" at most             */
} la_sr_entry_t;

/** @brief An archive being written.  The fields are la_sr.c's. */
typedef struct {
    la_sr_put_fn        put;       /**< the sink                       */
    void               *put_ctx;   /**< its pointer                    */
    const la_sr_comp_t *comp;      /**< the compressor, or NULL        */
    int64_t             mtime;     /**< the entries' time              */
    uint64_t            at;        /**< bytes written                  */
    uint64_t            samples;   /**< samples written                */
    la_sr_entry_t       entry[LA_SR_ENTRIES_MAX]; /**< written so far  */
    unsigned            entries;   /**< in @c entry                    */
    bool                in_chunk;  /**< the last entry is an open chunk */
    bool                closed;    /**< la_sr_close() ran               */
    la_sr_err_t         err;       /**< the first failure              */
} la_sr_t;

/**
 * @brief Start an archive: write `version` and `metadata`.
 *
 * @param w The archive.
 * @param info What the metadata says.
 * @param put The sink.
 * @param put_ctx Its pointer.
 * @param comp The compressor for the chunks, or NULL to store them.
 * @return LA_SR_OK; LA_SR_ARG for a bad @p info, NULL @p put, or a
 *         compressor without both functions; LA_SR_WRITE.
 */
la_sr_err_t la_sr_open(la_sr_t *w, const la_sr_info_t *info, la_sr_put_fn put,
                       void *put_ctx, const la_sr_comp_t *comp);

/**
 * @brief Add @p n samples, 1 byte each.
 *
 * @param w The archive.
 * @param s The samples; bit k of a byte is probe k+1.
 * @param n The count.
 * @return LA_SR_OK; LA_SR_CAP when the capture would pass the cap (nothing
 *         of @p s is written); LA_SR_WRITE, LA_SR_COMPRESS; the earlier
 *         failure.
 */
la_sr_err_t la_sr_samples(la_sr_t *w, const uint8_t *s, size_t n);

/**
 * @brief Add @p n samples, 4 bits each, low nibble of a byte first.
 *
 * @param w The archive.
 * @param p The packed samples, (n + 1) / 2 bytes; bit k of a nibble is
 *          probe k+1.
 * @param n The samples.
 * @return As la_sr_samples().
 */
la_sr_err_t la_sr_nibbles(la_sr_t *w, const uint8_t *p, size_t n);

/**
 * @brief Samples an edge capture makes at one sample per @p div ticks:
 *        (t_end - t_start) / div, rounded up.
 *
 * @param e The capture.
 * @param div Ticks a sample, at least 1.
 * @return The samples; 0 for @p div 0 or an empty capture.
 */
uint64_t la_sr_edge_samples(const la_sr_edges_t *e, uint32_t div);

/**
 * @brief The smallest divisor of @p e->tick_hz that brings @p e to at most
 *        @p cap samples and is no larger than the shortest gap between two
 *        edges, so every edge lands on a sample of its own.  The
 *        metadata's rate is then tick_hz / div, a whole number.
 *
 * @param e The capture.
 * @param cap Samples allowed, LA_SR_CAP_BYTES for the file.
 * @param div Receives the divisor; 1 when the capture fits as it is.
 * @return LA_SR_OK; LA_SR_ORDER for edges out of order or outside the
 *         capture; LA_SR_ARG for a tick rate of 0; LA_SR_CAP when no
 *         divisor below 2^32 does both.
 */
la_sr_err_t la_sr_edge_divisor(const la_sr_edges_t *e, uint64_t cap,
                               uint32_t *div);

/**
 * @brief Add an edge capture as samples, one per @p div ticks.  Sample i
 *        holds the levels after every edge whose (t - t_start) / div is i
 *        or less, and @c level0 before the first.
 *
 * @param w The archive.
 * @param e The capture.
 * @param div Ticks a sample, at least 1.
 * @return LA_SR_OK; LA_SR_ARG for @p div 0; LA_SR_ORDER (nothing written);
 *         LA_SR_CAP when the samples would pass the cap (nothing written);
 *         LA_SR_WRITE, LA_SR_COMPRESS; the earlier failure.
 */
la_sr_err_t la_sr_edges(la_sr_t *w, const la_sr_edges_t *e, uint32_t div);

/**
 * @brief End the archive: the last chunk, the central directory and the
 *        end record.  A capture of no samples gets one empty `logic-1-1`.
 *
 * @param w The archive.
 * @return LA_SR_OK when the archive is whole; else the failure, and the
 *         bytes written so far are no archive.
 */
la_sr_err_t la_sr_close(la_sr_t *w);

/**
 * @brief A failure's name for a log line or a sidecar.
 *
 * @param e The failure.
 * @return A constant string: "ok", "bad argument", "edge order", "over
 *         64MiB", "write failed", "compress failed", "closed"; "?" outside
 *         the enum.
 */
const char *la_sr_err_name(la_sr_err_t e);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_SR_H */
