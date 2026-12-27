/**
 * @file
 * @brief The servo node's channel stream on the panel: the slices of a
 *        long STREAM notification joined into one packet, and the model of
 *        RCNODE_T_SRV_WIN and RCNODE_T_SRV_PASS (protocols/rcnode) that the
 *        SERVO NODE screens read.  Pure C, under the host suite
 *        (test_srv_win); srv_node.c owns one.
 *
 * Slices.  The panel's Bluetooth LE host cuts a notification into events
 * of BLEU_EVT_DATA (40) bytes, in order (firmware/panel/main/panel_ble.h):
 * RCNODE_T_SRV_WIN's 124 bytes come as 40, 40, 40 and 4, RCNODE_T_SRV_PASS's
 * 62 as 40 and 22, each with its offset in the notification (the event's
 * h2) and the notification's number (h3).  srv_asm_feed() starts a packet
 * at offset 0 by the length its type names (RCNODE_T_SRV_TANS's by its
 * answers in byte 7: 9 + 13n, up to 243 bytes in 7 slices; srv_tun.h;
 * RCNODE_T_SRV_PAGE's by its registers in byte 10: 14 + 2n, up to 78 bytes
 * in 2 slices; rcnode_sub.h), and takes a slice after it
 * only from the same notification, at the offset joined so far, of
 * min(40, what is left) bytes.  Any other slice drops the part joined so
 * far (counted in broken); a slice past offset 0 never starts a packet.  So
 * a slice the panel's queue dropped costs that packet, and slices of two
 * notifications are never joined into one.  A packet of RCNODE_PKT_MAX or
 * less is one slice at offset 0 and passes as it is.
 *
 * The model:
 *
 * - Fresh: the last RCNODE_T_SRV_WIN is younger than SRV_WIN_STALE_MS
 *   (300ms, the node's T_ka).  Its age counts from its arrival, or from
 *   srv_win_expect() (the stream's start) before the first, so a stream
 *   that never starts ages too.
 * - Gaps: num counts the node's packets on its link; a step of 2 to
 *   SRV_WIN_JUMP_MAX counts the missing ones in gaps, a step of 0 counts in
 *   dups, any other step (the node restarted the stream) counts in
 *   restarts and no gap.  The stream at 10 packets a second (WINREP 2
 *   steps, the fallback of decision 1) counts no gaps: num moves by 1 a
 *   packet at either rate.
 * - Rate: packets in the last full second (per_s), 0 before one.
 * - Round trip: the panel's clock (low 16 bits) less the echoed ka_ms of
 *   each packet whose echo moved: rtt_ms (last) and rtt_max_ms; air_ms is
 *   rtt_ms less the node's ka_age_ms.  Not measured on hardware (plan
 *   measurement M2).
 * - Peaks: per channel the highest window maximum (max_ma, with current
 *   samples) since srv_win_reset_peaks() or the stream's start.
 * - Ring: the last SRV_WIN_RING (8) RCNODE_T_SRV_WIN with their arrival,
 *   so a reader that runs slower than the stream (the panel's frame task
 *   reads a copy of the model every frame) takes every packet: 400ms at 20
 *   packets a second.  srv_win_next() hands them out in order, once each.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Times and limits. @{ */
#define SRV_WIN_STALE_MS 300u  /**< RCNODE_T_SRV_WIN older than this is not
                                    fresh: the node's T_ka */
#define SRV_WIN_JUMP_MAX 200u  /**< a num step up to this counts its gap;
                                    10s at 20 packets a second */
#define SRV_WIN_SLICE    40u   /**< the panel's event: BLEU_EVT_DATA */
#define SRV_WIN_RING     8u    /**< RCNODE_T_SRV_WIN kept for srv_win_next() */
/** @} */

/** @brief One RCNODE_T_SRV_WIN of the ring with its arrival. */
typedef struct {
    rcnode_srv_win_t win;   /**< the packet */
    uint32_t         ms;    /**< its arrival, the panel's clock */
} srv_win_rec_t;

/** @brief A reader's place in the ring (srv_win_next()). */
typedef struct {
    uint32_t since_ms;  /**< the stream it read: srv_win_t.since_ms */
    uint32_t seen;      /**< packets of that stream handed out or passed */
    uint32_t missed;    /**< packets the ring dropped before it read them */
} srv_win_cursor_t;

/** @brief The joiner of a long notification's slices. */
typedef struct {
    uint8_t  buf[RCNODE_PKT_LONG]; /**< the packet so far */
    uint8_t  have;                 /**< bytes in buf; 0 none pending */
    uint8_t  want;                 /**< its length: srv_asm_len() */
    uint16_t note;                 /**< its notification's number */
    uint32_t joined;               /**< long packets joined */
    uint32_t broken;               /**< parts dropped: a slice missing */
} srv_asm_t;

/**
 * @brief The length of the packet a slice at offset 0 starts: by its type,
 *        RCNODE_T_SRV_TANS's by its answers (byte 7), RCNODE_T_SRV_PAGE's
 *        by its registers (byte 10).
 * @param data The slice.
 * @param len  Its bytes.
 * @return The packet's bytes; 0 for a NULL or empty slice, an unknown
 *         type, a slice too short to hold the count, or a count the type
 *         does not take (SRV_TANS over 18 answers, SRV_PAGE over 32
 *         registers).
 */
size_t srv_asm_len(const uint8_t *data, size_t len);

/**
 * @brief Nothing pending, counts 0.
 * @param a The joiner; NULL does nothing.
 */
void srv_asm_init(srv_asm_t *a);

/**
 * @brief Forget a part joined so far (a link's end); the counts stay.
 * @param a The joiner; NULL does nothing.
 */
void srv_asm_drop(srv_asm_t *a);

/**
 * @brief One slice.
 * @param a    The joiner.
 * @param data The slice.
 * @param len  Its bytes, 1 to SRV_WIN_SLICE.
 * @param off  Its offset in the notification (the event's h2).
 * @param note The notification's number (the event's h3).
 * @param out  Receives the packet when one is whole: the slice itself, or
 *             a.buf.
 * @param n    Receives its length.
 * @return true when @p out holds a packet to decode; false while a long
 *         one waits for its next slice, for a slice that belongs to no
 *         packet joined here, and for a NULL argument or an empty slice.
 */
bool srv_asm_feed(srv_asm_t *a, const uint8_t *data, size_t len,
                  uint16_t off, uint16_t note, const uint8_t **out, size_t *n);

/** @brief The stream's model. */
typedef struct {
    bool              have_win;  /**< win holds a packet of this stream */
    rcnode_srv_win_t  win;       /**< the last RCNODE_T_SRV_WIN */
    uint32_t          win_ms;    /**< its arrival */
    uint32_t          since_ms;  /**< the stream's start (srv_win_expect()) */
    bool              expect;    /**< since_ms is set */
    bool              have_pst;  /**< pst holds a packet of this stream */
    rcnode_srv_pass_t pst;       /**< the last RCNODE_T_SRV_PASS (pass-through stats) */
    uint32_t          pst_ms;   /**< its arrival */
    uint32_t          wins;      /**< RCNODE_T_SRV_WIN taken */
    uint32_t          gaps;      /**< packets missing by num */
    uint32_t          dups;      /**< packets with the last num again */
    uint32_t          restarts;  /**< num jumps not counted as gaps */
    uint16_t          per_s;     /**< packets in the last full second */
    uint16_t          sec_n;     /**< packets in the running second */
    uint32_t          sec_ms;    /**< its start */
    bool              rtt_ok;    /**< rtt_ms holds a round trip */
    uint16_t          rtt_ms;    /**< the last round trip, ms */
    uint16_t          rtt_max_ms; /**< the longest since the stream's start */
    uint16_t          air_ms;    /**< rtt_ms less the node's ka_age_ms */
    uint16_t          echo;      /**< the last ka_ms taken */
    int32_t           peak_ma[RCNODE_SRV_CH]; /**< highest max_ma since the reset */
    srv_win_rec_t     ring[SRV_WIN_RING]; /**< packet n (from 1) at
                                               (n - 1) % SRV_WIN_RING */
} srv_win_t;

/**
 * @brief No packet, nothing counted.
 * @param m The model; NULL does nothing.
 */
void srv_win_init(srv_win_t *m);

/**
 * @brief The stream starts now (the node took WINREP): the age counts from
 *        here; the packets, counts and peaks of an earlier stream go.
 * @param m      The model; NULL does nothing.
 * @param now_ms The clock, ms.
 */
void srv_win_expect(srv_win_t *m, uint32_t now_ms);

/**
 * @brief The stream ended (the link's end, a WINREP of 0): the model is
 *        cleared, the age counts no more.
 * @param m The model; NULL does nothing.
 */
void srv_win_stop(srv_win_t *m);

/**
 * @brief Take a decoded packet: RCNODE_T_SRV_WIN or RCNODE_T_SRV_PASS.
 * @param m      The model.
 * @param p      The packet.
 * @param now_ms Its arrival, ms, the panel's clock.
 * @return true when it was one of the two; false for another type or a
 *         NULL argument.
 */
bool srv_win_take(srv_win_t *m, const rcnode_pkt_t *p, uint32_t now_ms);

/**
 * @brief The last RCNODE_T_SRV_WIN's age.
 * @param m      The model.
 * @param now_ms The clock, ms.
 * @return ms since it came, or since srv_win_expect() before the first;
 *         UINT32_MAX without either, and for NULL.
 */
uint32_t srv_win_age(const srv_win_t *m, uint32_t now_ms);

/**
 * @brief Whether the last RCNODE_T_SRV_WIN is fresh: younger than
 *        SRV_WIN_STALE_MS.
 * @param m      The model; NULL is not.
 * @param now_ms The clock, ms.
 * @return true when the last RCNODE_T_SRV_WIN is fresh.
 */
bool srv_win_fresh(const srv_win_t *m, uint32_t now_ms);

/**
 * @brief The next RCNODE_T_SRV_WIN a reader has not had, oldest first.  A
 *        stream other than the cursor's (srv_win_expect() since) starts the
 *        cursor again at its first packet; packets the ring no longer holds
 *        are passed and counted in missed.
 * @param m The model, or a copy of it.
 * @param c The reader's cursor; zeros before its first call.
 * @return The packet with its arrival, NULL when none is new (and for a
 *         NULL argument).
 */
const srv_win_rec_t *srv_win_next(const srv_win_t *m, srv_win_cursor_t *c);

/**
 * @brief Reset every channel's peak.
 * @param m The model; NULL does nothing.
 */
void srv_win_reset_peaks(srv_win_t *m);

#ifdef __cplusplus
}
#endif
