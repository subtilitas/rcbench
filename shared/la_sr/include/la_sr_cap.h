/**
 * @file la_sr_cap.h
 * @brief A logic analyser (LA) capture as LA_DATA serves it, in one of the
 *        layouts of protocols/la/include/la_fmt.h, written as a sigrok
 *        session file through la_sr.h.
 *
 * The capture holds the state of a span of contiguous GPIO pins; the pins
 * the operator selected are a subset of it (@c mask).  The file holds the
 * selected pins only, one probe each, lowest GPIO first and named "GP<n>".
 *
 * Edge layouts (LA_SR_FMT_EDGE, LA_SR_FMT_WIDE): @c count stamps of 32
 * bits, then @c count states of 8 or 32 bits, every value little-endian.
 * The stamps count @c rate_hz ticks a second and wrap at 2^32; a step
 * between two events is taken modulo 2^32.  A change of the span that
 * leaves every selected pin as it was is dropped and counted.  Two
 * changes on one stamp are one edge, the later level.  The file's sample
 * rate is the stamp clock divided by la_sr_edge_divisor()'s divisor; the
 * capture ends one tick after its last event.
 *
 * Raw layouts (LA_SR_FMT_RAW4, LA_SR_FMT_RAW8): @c count samples of 4 bits
 * (low nibble first) or 8 bits at @c rate_hz.
 *
 * An edge capture needs a scratch array of one la_sr_edge_t per event: 16
 * bytes an event on a 64-bit host and on the panel, 1.3MB for the 83,558
 * events of a full 408KiB capture.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_LA_SR_CAP_H
#define RCBENCH_LA_SR_CAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "la_sr.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The layouts, numbered as link_la_format_t numbers them. */
typedef enum {
    LA_SR_FMT_NONE = 0, /**< no capture                         */
    LA_SR_FMT_EDGE = 1, /**< 32-bit stamps, 8-bit states        */
    LA_SR_FMT_WIDE = 2, /**< 32-bit stamps, 32-bit states       */
    LA_SR_FMT_RAW4 = 3, /**< 4 bits a sample, low nibble first  */
    LA_SR_FMT_RAW8 = 4, /**< 1 byte a sample                    */
} la_sr_fmt_t;

/** @brief Room for a probe's name: "GP" and two digits. */
#define LA_SR_CAP_NAME 8u

/** @brief A capture as it was fetched. */
typedef struct {
    la_sr_fmt_t    fmt;        /**< the layout                          */
    uint8_t        span_base;  /**< the GPIO of state bit 0             */
    uint32_t       mask;       /**< the selected pins' bits in a state  */
    uint32_t       rate_hz;    /**< raw: samples a second; edge: stamps */
    uint32_t       count;      /**< events (edge) or samples (raw)      */
    const uint8_t *data;       /**< the capture's bytes                 */
    uint32_t       bytes;      /**< their count                         */
} la_sr_cap_t;

/** @brief What a capture became in the file. */
typedef struct {
    unsigned probes;                           /**< probes in the file    */
    uint8_t  bit[LA_SR_PROBES_MAX];            /**< state bit of probe k  */
    char     name[LA_SR_PROBES_MAX][LA_SR_CAP_NAME]; /**< probe names     */
    uint64_t samplerate_hz;                    /**< the file's rate       */
    uint32_t div;                              /**< edge: stamps a sample */
    uint64_t samples;                          /**< samples in the file   */
    uint32_t edges;                            /**< edge: changes kept    */
    uint32_t dropped;                          /**< edge: changes of
                                                    unselected pins only,
                                                    dropped              */
    uint32_t merged;                           /**< edge: changes that
                                                    shared a stamp with
                                                    the one before       */
} la_sr_cap_info_t;

/**
 * @brief Check a capture and name its probes.
 *
 * @param c The capture.
 * @param info Receives the probes; the rest is 0.
 * @return LA_SR_OK; LA_SR_ARG for a NULL, an unknown layout, a rate of 0,
 *         a mask with no bit, more than LA_SR_PROBES_MAX bits or a bit
 *         past the layout's state, a GPIO past 99, or fewer bytes than the
 *         count takes.
 */
la_sr_err_t la_sr_cap_check(const la_sr_cap_t *c, la_sr_cap_info_t *info);

/**
 * @brief Write @p c as a whole archive: la_sr_open(), the samples,
 *        la_sr_close().
 *
 * @param w The archive's state.
 * @param c The capture.
 * @param scratch Edge layouts: room for @c count edges; raw: may be NULL.
 * @param scratch_n Edges @p scratch holds.
 * @param mtime The entries' time, seconds since 1970.
 * @param put The sink.
 * @param put_ctx Its pointer.
 * @param comp The compressor, or NULL to store the samples.
 * @param info Receives what the file holds; may be NULL.
 * @return LA_SR_OK when the archive is whole; LA_SR_ARG as
 *         la_sr_cap_check() or for too small a scratch; any failure of
 *         la_sr.h.
 */
la_sr_err_t la_sr_cap_write(la_sr_t *w, const la_sr_cap_t *c,
                            la_sr_edge_t *scratch, size_t scratch_n,
                            int64_t mtime, la_sr_put_fn put, void *put_ctx,
                            const la_sr_comp_t *comp, la_sr_cap_info_t *info);

/**
 * @brief The layout's name for a sidecar line: "edge", "wide edge", "raw
 *        4-bit", "raw 8-bit"; "none" for any other.
 *
 * @param f The layout.
 * @return A constant string.
 */
const char *la_sr_fmt_name(la_sr_fmt_t f);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_SR_CAP_H */
