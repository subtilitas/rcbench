/**
 * @file
 * @brief The IOmcu's one decoder of the receiver line: the listener of
 *        rx_port_tap() that decodes each byte once and hands the frames to the
 *        parts that asked for them, its takers.
 *
 * There are two takers.  RX_FRAMES_PASS is the pass-through to the PWM
 * outputs (rx_pass.c).  RX_FRAMES_PAGE is the RX_FRAME page (rx_frame_page.c),
 * which asks while RX_CTL holds the line with LINK_RX_BUS_FRAMES.
 *
 * | Event | The decoder |
 * |---|---|
 * | the first taker asks (rx_frames_on()) | starts fresh on the bus |
 * | a second one asks on SUMD or CRSF while it runs | goes on, its counters too; the second gets the frames whose bytes all came after it asked |
 * | the only taker asks on S.BUS or PPM | starts fresh: the S.BUS scale is part of the ask, and PPM locks the channel count from its first frame |
 * | a second one asks on S.BUS or PPM, or for another bus than the one decoded | goes on as it was; the ask is refused, since a fresh start would take the frames from the first |
 * | a byte with a parity or framing error, or after a loss | drops the frame in progress, once for each taker |
 * | a frame with a wrong tail or CRC; on PPM also a glitch or a missed edge | dropped, once for each taker |
 * | on CRSF, which ends a frame by its length alone: no byte for RX_FRAMES_IDLE_MS on the line | the bytes held are looked through: a whole frame behind a wrong length byte goes out, the rest is dropped.  S.BUS and SUMD end such a frame by their own gap, PPM by its sync slot |
 * | a taker leaves (rx_frames_off()) | goes on for the other; without one it ends and bytes are ignored |
 * | the line's session changes (rx_frames_line()) | starts fresh on the line's bus |
 *
 * A frame counts from the time its own last byte arrived, also when the decoder
 * held it and a later byte, or the idle line, let it out.
 *
 * A drop is reported before the frame the same byte completes.  The module
 * runs in the main loop of core 0 only.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RX_FRAMES_H
#define RCBENCH_RX_FRAMES_H

#include <stdbool.h>
#include <stdint.h>

#include "rxbus.h"
#include "rxbus_crsf.h"
#include "rxbus_ppm.h"
#include "rxbus_sbus.h"
#include "rxbus_sumd.h"
#include "rxu_ring.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The line is idle after this long without a byte, ms: 3 times the
 *         longest CRSF frame on it (64 bytes, 1.5ms), and less than the 6.0ms
 *         between two frames at 150Hz.  Judged by the times the bytes arrived,
 *         rounded to 1ms, so a stall of the main loop is no idle line.  2ms is
 *         within that rounding and cuts frames of a clean line; from 7ms on a
 *         false header holds more frames back (test_rx_pass_bound). */
#define RX_FRAMES_IDLE_MS 5u

/** @brief Bytes whose arrival is kept: a power of 2, more than a decoder
 *         holds. */
#define RX_FRAMES_TIMES 128u

/** @brief Who takes frames. */
typedef enum {
    RX_FRAMES_PAGE = 0,  /**< the page with the newest frame                 */
    RX_FRAMES_PASS,      /**< the pass-through to the PWM outputs            */
    RX_FRAMES_TAKERS     /**< takers                                         */
} rx_frames_who_t;

/** @brief What a taker is called with. */
typedef struct {
    /** @brief A complete frame, in the pass that took its last byte, which
     *         arrived @p late_ms before @p now_ms. */
    void (*frame)(void *ctx, const rxbus_frame_t *f, uint32_t now_ms,
                  uint32_t late_ms);
    /** @brief A frame the decoder dropped, or a byte or a loss that spoilt
     *         the one in progress.  @p now_ms is the clock of the last byte
     *         taken: a loss without a byte has none of its own. */
    void (*dropped)(void *ctx, uint32_t now_ms);
    void *ctx;           /**< the first argument of both                     */
} rx_frames_taker_t;

/** @brief What was counted since the decoder started. */
typedef struct {
    rxbus_stats_t dec;   /**< the decoder's counters; resyncs and bad_tail
                              stop at 65535                                  */
    uint32_t      cut;   /**< bytes with a parity, framing or loss flag, and
                              losses no byte says: each ended the frame in
                              progress; stops at 65535                       */
} rx_frames_counts_t;

/** @brief The decoder.  Not to be moved after rx_frames_on(). */
typedef struct {
    union {
        rxbus_sbus_t sbus;   /**< the S.BUS decoder                          */
        rxbus_sumd_t sumd;   /**< the SUMD decoder                           */
        rxbus_ppm_t  ppm;    /**< the PPM decoder                            */
        rxbus_crsf_t crsf;   /**< the CRSF decoder                           */
    };                       /**< the one in use: one at a time, so the IOmcu
                                  keeps the size of the larger               */
    rxbus_t      *dec;       /**< the one in use, or NULL while no taker asks */
    rxbus_stats_t seen;      /**< its counters at the last byte              */
    rx_frames_taker_t taker[RX_FRAMES_TAKERS]; /**< the takers               */
    uint16_t      since[RX_FRAMES_TAKERS]; /**< bytes since the taker joined a
                                  decoder that ran; 0xFFFF for no frame older
                                  than its ask                               */
    uint16_t      resyncs;   /**< the decoder's resyncs since it started,
                                  stopped at 65535; its own counter wraps    */
    uint16_t      bad;       /**< its bad_tail, the same                     */
    uint16_t      cut;       /**< bytes with an error and losses since the
                                  decoder started, stopped at 65535: each
                                  ended the frame in progress                */
    uint32_t      last_ms;   /**< the clock of the last byte                 */
    uint32_t      byte_ms;   /**< when the last byte arrived                 */
    uint16_t      at[RX_FRAMES_TIMES]; /**< when each of the last bytes arrived,
                                  the low 16 bits of the ms                  */
    uint8_t       n_at;      /**< bytes taken, modulo 256: the newest is at
                                  n_at - 1                                   */
    uint32_t      lag_ms;    /**< how far behind the line the last step left
                                  the decoder, ms; 0 with no byte waiting.
                                  Silence and ages are judged at the clock
                                  less this                                  */
    uint16_t      session;   /**< rx_port_t::session as last seen            */
    uint8_t       on;        /**< bit w: taker w asks                        */
    uint8_t       bus;       /**< the bus decoded, an rxbus_id_t; 0xFF none  */
    uint8_t       scale;     /**< the S.BUS scale, an sbus_scale_t; 0 for
                                  another bus                                */
} rx_frames_t;

/**
 * @brief Nothing decoded, no taker.
 *
 * @param f The decoder; NULL changes nothing.
 */
void rx_frames_init(rx_frames_t *f);

/**
 * @brief Registers a taker.  It gets nothing before it asks.
 *
 * @param f   The decoder.
 * @param who Which one.
 * @param t   Its functions, copied; both set.
 */
void rx_frames_taker(rx_frames_t *f, rx_frames_who_t who,
                     const rx_frames_taker_t *t);

/**
 * @brief A taker asks for the frames of the line's bus.
 *
 * @param f     The decoder.
 * @param who   Which one.
 * @param bus   The bus, an rxbus_id_t.
 * @param scale The S.BUS scale, an sbus_scale_t; not read for another bus.
 * @return      false for a bus with no decoder here (S.BUS, SUMD, CRSF and PPM
 *              have one), and while the other taker is on, unless both ask
 *              for the same bus and it is SUMD or CRSF; nothing changes
 *              then.
 */
bool rx_frames_on(rx_frames_t *f, rx_frames_who_t who, uint8_t bus,
                  uint8_t scale);

/**
 * @brief A taker wants no more frames.
 *
 * @param f   The decoder.
 * @param who Which one.
 */
void rx_frames_off(rx_frames_t *f, rx_frames_who_t who);

/**
 * @brief The line as it stands, after every write of RX_CTL and in every pass:
 *        a session the decoder has not seen (OPEN, REFORMAT, CLOSE) starts it
 *        fresh on the line's bus, or ends it on a bus without a decoder.
 *
 * @param f       The decoder.
 * @param session rx_port_t::session.
 * @param bus     The bus the line holds, 0xFF for none.
 */
void rx_frames_line(rx_frames_t *f, uint16_t session, uint8_t bus);

/**
 * @brief The counters since the decoder started.
 *
 * @param f   The decoder.
 * @param out Takes them; all 0 while no taker asks.
 */
void rx_frames_counts(const rx_frames_t *f, rx_frames_counts_t *out);

/**
 * @brief The bytes of the newest complete frame.
 *
 * @param f   The decoder.
 * @param out Takes them.
 * @param max Room in @p out.
 * @return    Bytes copied; 0 while no taker asks.
 */
unsigned rx_frames_raw(const rx_frames_t *f, uint8_t *out, unsigned max);

/**
 * @brief The newest report of the receiver's radio link.
 *
 * @param f   The decoder.
 * @param out Takes it; left alone while there is none.
 * @param seq Takes a number that changes with every report.
 * @return    false while no report came, on a bus that has none, and while no
 *            taker asks.
 */
bool rx_frames_link(const rx_frames_t *f, rxbus_link_t *out, uint32_t *seq);

/**
 * @brief The listener of rx_port_tap(): one byte of the line.
 *
 * @param ctx     The rx_frames_t.
 * @param ev      The byte; NULL at the end of a step, which sets lag_ms.
 * @param now_ms  The clock of this pass, ms.
 * @param late_ms Whole ms since the byte arrived; with no byte, the lag.
 * @return true while a taker asks: the byte was decoded.
 */
bool rx_frames_tap(void *ctx, const rxu_ev_t *ev, uint32_t now_ms,
                   uint32_t late_ms);

/**
 * @brief The ms from @p since to the time the line has been read to.
 *
 * @param f      The decoder.
 * @param now_ms The clock, ms.
 * @param since  An earlier time, ms, up to 2^31ms back.
 * @return       0 when @p since is after that time: bytes that arrived before
 *               it still wait.
 */
uint32_t rx_frames_elapsed(const rx_frames_t *f, uint32_t now_ms,
                           uint32_t since);

/**
 * @brief The listener of a loss on the line: the frame in progress is dropped.
 *
 * @param ctx The rx_frames_t.
 */
void rx_frames_tap_lost(void *ctx);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RX_FRAMES_H */
