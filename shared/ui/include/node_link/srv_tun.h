/**
 * @file
 * @brief The panel's end of the servo node's page tunnel: one job of link
 *        frames for the node's IOmcu at a time, sent as RCNODE_OP_SRV_TUN
 *        writes of at most RCNODE_TUN_N_MAX (18) frames, the node's
 *        RCNODE_T_SRV_TANS answers matched by tag, the 1000ms answer limit,
 *        BUSY retried, the link's end and a STOP.  Pure C, under the host
 *        suite (test_srv_tun); the `blec` task owns one beside srv_node.h,
 *        whose write scheduler sends it (protocols/rcnode/include/rcnode_tun.h).
 *
 * The rules it holds:
 *
 * - One job at a time, of 1 to SRV_TUN_JOB_MAX (144) frames.  It goes as
 *   SRV_TUN writes of n frames each, n = rcnode_tun_n_for_mtu() of the
 *   link's ATT (attribute protocol) MTU (maximum transmission unit), 18 at
 *   an MTU of 246 or more: a job of 138 frames is 7 writes of 18 and one
 *   of 12.  The next write waits for the answer to the one before.
 * - A SRV_TUN is a KEEPALIVE at the node.  srv_node.h sends it in the
 *   KEEPALIVE's place and only when one is due and allowed: the control
 *   task passed within SRV_ALIVE_MS (100ms), the stream runs.  Its
 *   RCNODE_KA_* flags and clock are stamped at that send
 *   (srv_tun_build()), so a batch queued before a STOP never carries a
 *   flag older than the write.  A write the panel's own stack does not send
 *   goes again; only an ATT error of the node ends the tunnel on the link.
 * - A tag 1 to 255 (rcnode_tun_tag_next()) names each write; an answer
 *   whose tag is not the write's in hand is late and dropped (counted).
 * - No answer within SRV_TUN_ANSWER_MS (1000ms) from the acknowledged
 *   write ends the job as SRV_TUN_TIMEOUT.  999ms is in time; an answer
 *   at 1000ms is TIMEOUT even when it comes before the next tick.  A write the
 *   host stack does not acknowledge ends it the same way after its own
 *   BLEU_WRITE_MS (1000ms); a write the node refuses (built before the
 *   tunnel) ends it as SRV_TUN_NONE and no SRV_TUN goes again on that link.
 * - BUSY (the node still runs an earlier batch) runs nothing: the same
 *   write goes again at the next KEEPALIVE while the first BUSY of it is
 *   younger than SRV_TUN_BUSY_MS (1000ms); at 1000ms the job ends as
 *   SRV_TUN_BUSY, a retry not yet sent included.
 * - DONE with fewer answers than frames is a NACK (negative acknowledge),
 *   the node's last answer: the job ends DONE there.  REFUSED, NO ANSWER,
 *   DROPPED and CLOSED end it with the answers before.  Nothing is sent
 *   again after any of them: a write that was DROPPED may have landed.
 * - A STOP (srv_tun_panel()): a write not yet sent is not sent; the job
 *   ends SRV_TUN_NOT_SENT when nothing of it went, else SRV_TUN_DROPPED.  A
 *   write in flight waits for the node's own answer.  While stopped a new
 *   job ends SRV_TUN_NOT_SENT at once.
 * - A write due that no KEEPALIVE takes for 1000ms (the control task
 *   stalled, the stream stopped) ends the job: SRV_TUN_TIMEOUT when a
 *   write of it went, SRV_TUN_NOT_SENT when none did.
 * - The link's end fails the job: SRV_TUN_LINK_END when a write of it
 *   went, SRV_TUN_NOT_SENT when none did.
 *
 * Every function of one tunnel is called from one task.  Times are
 * unsigned differences of a free-running 32-bit ms clock.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rcnode.h"
#include "rcnode_tun.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Limits and times. @{ */
#define SRV_TUN_JOB_MAX   144u  /**< frames of one job: 8 writes of 18 */
#define SRV_TUN_ANSWER_MS 1000u /**< no SRV_TANS this long after the
                                     acknowledged write: SRV_TUN_TIMEOUT */
#define SRV_TUN_BUSY_MS   1000u /**< BUSY is sent again while its first is
                                     younger than this */
#define SRV_TUN_ATT_BASE 0x100u /**< a write's status above this and below
                                     SRV_TUN_ATT_END is the node's ATT
                                     (attribute protocol) error */
#define SRV_TUN_ATT_END  0x200u /**< the end of the ATT errors */
/** @} */

/** @brief How a job ended: the node's RCNODE_TUN_* status, then the
 *         panel's own. */
typedef enum {
    SRV_TUN_DONE      = RCNODE_TUN_DONE,      /**< every frame answered, or
                                                   the last answer a NACK */
    SRV_TUN_REFUSED   = RCNODE_TUN_REFUSED,   /**< the node's allowed list */
    SRV_TUN_NO_ANSWER = RCNODE_TUN_NO_ANSWER, /**< the node's IOmcu did not
                                                   answer in 1000ms */
    SRV_TUN_DROPPED   = RCNODE_TUN_DROPPED,   /**< a STOP, an all-off write,
                                                   the screen's OFF or the
                                                   link's end at the node */
    SRV_TUN_BUSY      = RCNODE_TUN_BUSY,      /**< BUSY for SRV_TUN_BUSY_MS */
    SRV_TUN_CLOSED    = RCNODE_TUN_CLOSED,    /**< the node's gate is shut */
    SRV_TUN_TIMEOUT,    /**< no answer within SRV_TUN_ANSWER_MS, or the
                             write unacknowledged */
    SRV_TUN_LINK_END,   /**< the link ended after a write of the job went */
    SRV_TUN_NOT_SENT,   /**< nothing went: a STOP, no link or no room */
    SRV_TUN_NONE,       /**< the node refused SRV_TUN: built before it */
    SRV_TUN_STATUS_COUNT /**< the number of statuses */
} srv_tun_status_t;

/** @brief One job: frames in, answers and status out.  The caller owns it;
 *         the tunnel holds it from srv_tun_put() to srv_tun_take(). */
typedef struct {
    rcnode_tun_frame_t f[SRV_TUN_JOB_MAX];   /**< the frames, n of them */
    uint16_t           n;                    /**< 1 to SRV_TUN_JOB_MAX */
    rcnode_tun_frame_t ans[SRV_TUN_JOB_MAX]; /**< the answers, got of them */
    uint16_t           got;                  /**< frames answered */
    uint8_t            status;               /**< srv_tun_status_t */
} srv_tun_job_t;

/** @brief Where the job in hand stands. */
typedef enum {
    SRV_TUN_IDLE = 0,  /**< no job */
    SRV_TUN_DUE,       /**< a write waits for the next KEEPALIVE */
    SRV_TUN_WRITING,   /**< a write in flight, not acknowledged */
    SRV_TUN_WAITING,   /**< acknowledged, its answer awaited */
} srv_tun_state_t;

/** @brief The tunnel.  Its members are private but for the tests. */
typedef struct {
    srv_tun_job_t *job;     /**< the job in hand, NULL none */
    srv_tun_job_t *ended;   /**< a job ended, until srv_tun_take() */
    uint8_t  state;         /**< srv_tun_state_t */
    uint16_t chunk;         /**< frames of the write in hand */
    bool     went;          /**< a write of the job went */
    bool     went_before;   /**< went before the write in flight */
    uint8_t  tag;           /**< the write's tag; the last one when idle */
    uint32_t acked_ms;      /**< when the write was acknowledged */
    uint32_t due_ms;        /**< when the write in hand became due */
    bool     busy_any;      /**< a BUSY came for the write in hand */
    uint32_t busy_ms;       /**< when the first came */
    bool     stopped;       /**< the panel stands stopped */
    bool     none;          /**< the node refused SRV_TUN on this link */
    uint8_t  wire[RCNODE_TUN_MAX]; /**< the write's bytes */
    uint16_t wire_len;      /**< their count */
    uint32_t writes;        /**< SRV_TUN handed to the central */
    uint32_t answers;       /**< SRV_TANS taken */
    uint32_t late;          /**< SRV_TANS of no write in hand, dropped */
    uint32_t bad;           /**< SRV_TANS that did not decode or fit */
    uint32_t busies;        /**< BUSY answers sent again */
    uint32_t resends;       /**< writes the panel's stack did not send,
                                 sent again */
    uint32_t ends[SRV_TUN_STATUS_COUNT]; /**< jobs ended, by status */
} srv_tun_t;

/** @brief Clear: no job, tag 0.  @param t NULL does nothing. */
void srv_tun_init(srv_tun_t *t);

/**
 * @brief Take a job.  It ends at once as SRV_TUN_NOT_SENT while stopped
 *        and as SRV_TUN_NONE on a link whose node refused SRV_TUN.
 * @param t      The tunnel.
 * @param job    The job: n 1 to SRV_TUN_JOB_MAX; held to srv_tun_take().
 * @param now_ms The clock, ms.
 * @return false, and the job not taken, for NULL, a bad n, or a job
 *         already in hand or ended and not taken.
 */
bool srv_tun_put(srv_tun_t *t, srv_tun_job_t *job, uint32_t now_ms);

/**
 * @brief Whether a write waits to go.
 * @param t The tunnel; NULL is not.
 * @return true in SRV_TUN_DUE.
 */
bool srv_tun_due(const srv_tun_t *t);

/**
 * @brief Build the next write into the tunnel's wire buffer, stamped with
 *        the KEEPALIVE's flags and clock of this send.  Nothing changes
 *        until srv_tun_sent().  An MTU too small for one frame ends the job
 *        as SRV_TUN_NOT_SENT.
 * @param t     The tunnel.
 * @param ka    RCNODE_KA_* as the KEEPALIVE would carry them now.
 * @param ka_ms The panel's clock, ms, low 16 bits, as the KEEPALIVE's.
 * @param mtu   The link's ATT MTU, 0 unknown (23).
 * @param now_ms The clock, ms: srv_tun_tick()'s limits are checked first, so
 *               no write goes after its deadline.
 * @return The write's length, 0 when none is due.
 */
uint16_t srv_tun_build(srv_tun_t *t, uint8_t ka, uint16_t ka_ms,
                       uint16_t mtu, uint32_t now_ms);

/**
 * @brief The write srv_tun_build() made went to the central.
 * @param t      The tunnel; NULL does nothing.
 * @param now_ms The clock, ms.
 */
void srv_tun_sent(srv_tun_t *t, uint32_t now_ms);

/**
 * @brief The write in flight ended at the central.
 * @param t      The tunnel; NULL, or no write in flight, does nothing.
 * @param ok     Acknowledged.
 * @param status The status of a failure: BLEU_STATUS_TIMEOUT ends the job
 *               SRV_TUN_TIMEOUT, BLEU_STATUS_LOST SRV_TUN_LINK_END, an
 *               ATT error of the node (above SRV_TUN_ATT_BASE, below
 *               SRV_TUN_ATT_END) SRV_TUN_NONE; any other (the panel's own
 *               stack did not send it) makes the write due again, within
 *               the 1000ms it has been due.
 * @param now_ms The clock: the answer's 1000ms run from here.
 */
void srv_tun_written(srv_tun_t *t, bool ok, uint16_t status,
                     uint32_t now_ms);

/**
 * @brief One STREAM packet: taken when it is a RCNODE_T_SRV_TANS.
 * @param t      The tunnel; NULL takes nothing.
 * @param pkt    The packet, joined.
 * @param len    Its length.
 * @param now_ms The clock, ms.
 * @return true for a SRV_TANS, matched, late or bad.
 */
bool srv_tun_feed(srv_tun_t *t, const uint8_t *pkt, size_t len,
                  uint32_t now_ms);

/**
 * @brief The 1000ms limits: an answer, and a write due that no KEEPALIVE
 *        took (SRV_TUN_TIMEOUT when a write of the job went, else
 *        SRV_TUN_NOT_SENT).
 * @param t      The tunnel; NULL does nothing.
 * @param now_ms The clock, ms.
 */
void srv_tun_tick(srv_tun_t *t, uint32_t now_ms);

/**
 * @brief The panel's state, every pass: stopped (a STOP latched, touch
 *        dead or a STOP owed) ends a job whose write has not gone.
 * @param t       The tunnel; NULL does nothing.
 * @param stopped The panel stands stopped.
 */
void srv_tun_panel(srv_tun_t *t, bool stopped);

/**
 * @brief The link came up or ended.  Up: SRV_TUN may go again.  Down: the
 *        job ends, SRV_TUN_LINK_END when a write of it went, else
 *        SRV_TUN_NOT_SENT.
 * @param t  The tunnel; NULL does nothing.
 * @param up The link came up.
 */
void srv_tun_link(srv_tun_t *t, bool up);

/**
 * @brief The job that ended, once: the tunnel lets go of it.
 * @param t The tunnel; NULL takes nothing.
 * @return The job with got and status set, or NULL.
 */
srv_tun_job_t *srv_tun_take(srv_tun_t *t);

/**
 * @brief The longest a job of @p n frames can take before srv_tun.h's
 *        limits end it: per write 1000ms due, 1000ms to the
 *        acknowledgement, 1000ms to the answer, 1000ms of BUSY and one
 *        more write of 3000ms.
 * @param n   The frames.
 * @param mtu The ATT MTU, 0 unknown (23).
 * @return ms; 0 when not one frame fits the MTU.
 */
uint32_t srv_tun_job_ms_max(uint16_t n, uint16_t mtu);

/**
 * @brief Whether SRV_TUN may go on this link: the node did not refuse it.
 * @param t The tunnel; NULL is not.
 * @return true until a refusal, again on the next link.
 */
bool srv_tun_usable(const srv_tun_t *t);

/**
 * @brief The writes a job of @p n frames takes at @p mtu.
 * @param n   The frames.
 * @param mtu The ATT MTU, 0 unknown (23).
 * @return ceil(n / rcnode_tun_n_for_mtu(mtu)); 0 when not one frame fits.
 */
uint16_t srv_tun_writes_for(uint16_t n, uint16_t mtu);

#ifdef __cplusplus
}
#endif
