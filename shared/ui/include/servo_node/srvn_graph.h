/**
 * @file
 * @brief SERVO NODE's traces: the last 10s and the last 60s of every
 *        channel's current, pulse in, pulse out and port voltage, built
 *        from the node's RCNODE_T_SRV_WIN packets (srv_win.h) for the GRAPH
 *        tab and the channel view.  Pure C, under the host suite
 *        (test_srvn_graph).
 *
 * Time is the stream's own: each packet moves it by its number's step
 * times the stream's period (RCNODE_SRV_WIN_MS, 50ms, at 20 packets a
 * second; 100ms at 10), never by its arrival, so the radio's jitter moves
 * no sample.  Each span is a ring of SRVN_GRAPH_N (200) buckets: 50ms
 * each over 10s, 300ms each over 60s.  A bucket holds the mean of the
 * values its packets carry: a channel without current samples, a pulse of
 * 0 (none, lost or DShot) and a port without voltage samples add nothing,
 * and a bucket with nothing reads as no sample.
 *
 * Gaps: a bucket is joined to the bucket before it only when every packet
 * in it followed its predecessor by a number step of 1.  A packet the
 * radio lost (a step of 2 to SRV_WIN_JUMP_MAX) breaks the trace at the
 * first bucket after it; the missing time stays empty and is never drawn
 * across.  A step past SRV_WIN_JUMP_MAX (the node restarted its stream)
 * breaks the trace too and moves time by one period.  A packet with the
 * last number again is not taken.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Buckets a span holds. */
#define SRVN_GRAPH_N 200

/** @brief A bucket with no value. */
#define SRVN_GRAPH_NONE INT16_MIN

/** @brief The spans. */
typedef enum {
    SRVN_SPAN_10S = 0, /**< 200 buckets of 50ms */
    SRVN_SPAN_60S,     /**< 200 buckets of 300ms */
    SRVN_SPANS         /**< the number of spans */
} srvn_span_t;

/** @brief The quantities a bucket holds. */
typedef enum {
    SRVN_Q_CURRENT = 0, /**< the windows' mean current, mA */
    SRVN_Q_IN,          /**< pulse in, µs */
    SRVN_Q_OUT,         /**< pulse out, µs */
    SRVN_Q_VOLT,        /**< the port's mean voltage, mV */
    SRVN_QS             /**< the number of quantities */
} srvn_q_t;

/** @brief One span. */
typedef struct {
    int16_t  v[SRVN_GRAPH_N][RCNODE_SRV_CH][SRVN_QS]; /**< the buckets' means */
    uint32_t id[SRVN_GRAPH_N];   /**< the bucket's number + 1; 0 never used */
    bool     join[SRVN_GRAPH_N]; /**< joined to the bucket before it */
    int32_t  sum[RCNODE_SRV_CH][SRVN_QS]; /**< the open bucket's sums */
    uint16_t cnt[RCNODE_SRV_CH][SRVN_QS]; /**< and their counts */
    uint32_t open;               /**< the open bucket's number */
    bool     have;               /**< a bucket is open */
} srvn_span_buf_t;

/** @brief The traces. */
typedef struct {
    srvn_span_buf_t span[SRVN_SPANS]; /**< 10s, 60s */
    uint32_t tick;      /**< the newest packet's time, 50ms ticks */
    uint16_t last_num;  /**< its number */
    bool     have;      /**< a packet was taken */
} srvn_graph_t;

/**
 * @brief Nothing held: the node went, or another came.
 * @param g The traces; NULL does nothing.
 */
void srvn_graph_reset(srvn_graph_t *g);

/**
 * @brief Take one RCNODE_T_SRV_WIN.
 * @param g     The traces.
 * @param w     The packet.
 * @param steps The stream's period in RCNODE_SRV_WIN_MS: 1 or 2; 0 reads
 *              as 1.
 * @return true when it was taken; false for its number again and for a
 *         NULL argument.
 */
bool srvn_graph_take(srvn_graph_t *g, const rcnode_srv_win_t *w, unsigned steps);

/**
 * @brief One bucket of a trace, the newest last.
 * @param g    The traces.
 * @param s    The span.
 * @param k    The channel, 0 to 8.
 * @param q    The quantity.
 * @param i    The bucket: SRVN_GRAPH_N - 1 the newest (the open one), 0 the
 *             oldest of the span.
 * @param join Receives whether the trace is drawn from bucket i - 1 to it;
 *             NULL takes nothing.
 * @return Its mean; SRVN_GRAPH_NONE for none (no packet, nothing of that
 *         quantity, older than the span, a bad argument).
 */
int16_t srvn_graph_at(const srvn_graph_t *g, srvn_span_t s, unsigned k,
                      srvn_q_t q, int i, bool *join);

/**
 * @brief Whether a bucket holds a packet, values or none: a bucket without
 *        one is time the stream's period skips (every other 50ms at 10
 *        packets a second) or a gap.
 * @param g The traces.  @param s The span.  @param i The bucket, as
 *          srvn_graph_at()'s.
 * @return true when a bucket holds a packet, values or none.
 */
bool srvn_graph_held(const srvn_graph_t *g, srvn_span_t s, int i);

/**
 * @brief The buckets of a span that hold a packet.
 * @param g The traces.  @param s The span.
 * @return 0 to SRVN_GRAPH_N.
 */
int srvn_graph_count(const srvn_graph_t *g, srvn_span_t s);

/**
 * @brief The lowest and highest value of a quantity over a span, of the
 *        channels in @p mask: what a scale is chosen from.
 * @param g The traces.  @param s The span.  @param mask Bit k: channel k.
 * @param q The quantity.
 * @param lo Receives the lowest.  @param hi Receives the highest.
 * @return false without a value (lo and hi untouched).
 */
bool srvn_graph_range(const srvn_graph_t *g, srvn_span_t s, uint16_t mask,
                      srvn_q_t q, int *lo, int *hi);

/**
 * @brief A trace's top: the smallest of 1A, 2A, 3A, 5A and 10A that holds
 *        @p max_ma.
 * @param max_ma The highest current, mA; SRVN_GRAPH_NONE or less reads 1A.
 * @return The top, mA.
 */
int srvn_graph_top_ma(int max_ma);

#ifdef __cplusplus
}
#endif
