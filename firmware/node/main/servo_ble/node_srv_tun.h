/**
 * @file node_srv_tun.h
 * @brief The servo node's page tunnel (RCNODE_OP_SRV_TUN, rcnode_tun.h):
 *        one batch of a central's link frames, judged and run on the
 *        IOmcu's UART one exchange at a time.  Pure C, under the host suite
 *        (test_node_srv_tun); node_srv_tunq.c is its glue on `srv`.
 *
 * Each frame has to be one request whose answer is one frame: a READ of 1
 * to LINK_CAN_REGS_PER_FRAME (4) registers or a WRITE of 1 to 4.  It is
 * judged when its turn comes, in this order:
 *
 * | Check | Ends the batch as |
 * | --- | --- |
 * | not a one-frame READ or WRITE (READ_HELD, an answer op, 0 or more than 4 registers, a bad identifier) | REFUSED |
 * | a WRITE that reaches a register outside ntun_allowed()'s list | REFUSED |
 * | a WRITE while the gate is shut (may_write: SRV_POWER's ON rule) | CLOSED |
 * | a command that switches a session's supply on (ntun_powers()) after an OFF pressed on the node (may_power) | CLOSED |
 * | a READ on a link not accepted (may_read) | CLOSED |
 *
 * A frame that passes runs as the node's own exchange (ops' xchg, the
 * node's link host and exchange numbers); its answer goes back with the
 * central's exchange number.  A NACK ends the batch as DONE with the NACK
 * as its last answer; an exchange that gives way to CONTROL, the screen's
 * OFF or the all-off writes ends it as DROPPED; no answer, or an answer
 * RCNODE_TUN_ANSWER_MS (1000ms) or more after the frame's start, ends it
 * as NO ANSWER.  ntun_pump() and ntun_drop() end a batch at once as
 * DROPPED (a STOP, the all-off writes owed, the link's end); a batch that
 * carries the STOP flag never runs.  ntun_work() runs one frame per
 * call, so the task's other work (CONTROL, the screen's OFF, the all-off
 * writes) goes between two frames of a batch.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "link_msg.h"
#include "rcnode_tun.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief How one exchange ended. */
typedef enum {
    NTUN_X_ANSWERED = 0, /**< answered: reply holds DATA, ACK or NACK */
    NTUN_X_NO_ANSWER,    /**< unanswered at the link host's timeout */
    NTUN_X_GAVE_WAY,     /**< given up for CONTROL, the screen's OFF or the all-off writes */
} ntun_x_t;

/** @brief What ntun_work() did. */
typedef enum {
    NTUN_IDLE = 0, /**< no batch */
    NTUN_STEP,     /**< one frame ran; the batch goes on, or it ended by ntun_drop() meanwhile */
    NTUN_END,      /**< the batch ended: its answer is in *end */
} ntun_step_t;

/** @brief The node's side: the exchange, the clock and the two gates. */
typedef struct {
    ntun_x_t  (*xchg)(void *ctx, const link_msg_t *req, link_msg_t *reply); /**< one request and its answer */
    uint32_t (*now_ms)(void *ctx);   /**< the ms clock */
    bool     (*may_write)(void *ctx); /**< the gate for a WRITE */
    bool     (*may_read)(void *ctx);  /**< an accepted link, for a READ */
    bool     (*may_power)(void *ctx); /**< no OFF pressed on the node keeps a
                                           session's output off (node_srv_grant.h) */
    void      *ctx;                   /**< passed to each */
} ntun_ops_t;

/** @brief The tunnel's state: one batch at most. */
typedef struct {
    bool               busy;  /**< a batch taken and not ended */
    uint8_t            gen;   /**< counts the batches taken and dropped */
    uint8_t            done;  /**< its frames answered */
    rcnode_tun_t       b;     /**< the batch */
    rcnode_tun_frame_t ans[RCNODE_TUN_N_MAX]; /**< the answers so far */
    uint32_t           batches; /**< batches taken, modulo 2^32 */
    uint32_t           ends[RCNODE_TUN_STATUS_MAX + 1u]; /**< ends by status, BUSY included */
} ntun_t;

/**
 * @brief No batch, every count 0.
 * @param t The tunnel.
 */
void ntun_init(ntun_t *t);

/**
 * @brief A batch from the central.
 * @param t   The tunnel.
 * @param b   The batch, decoded (rcnode_dec_tun()).
 * @param end Receives its BUSY answer when another batch is in flight.
 * @return true when taken; false with *end to send.
 */
bool ntun_take(ntun_t *t, const rcnode_tun_t *b, rcnode_tans_t *end);

/**
 * @brief The BUSY answer to a batch that did not run, n 0; counted.
 * @param t   The tunnel; NULL counts nothing.
 * @param tag The batch's tag.
 * @param end Receives the answer.
 */
void ntun_busy(ntun_t *t, uint8_t tag, rcnode_tans_t *end);

/**
 * @brief End the batch in flight as DROPPED: a STOP, the all-off writes
 *        owed or the link's end.
 * @param t   The tunnel.
 * @param end Receives its answer: the frames answered before the drop.
 * @return true when a batch ended.
 */
bool ntun_drop(ntun_t *t, rcnode_tans_t *end);

/**
 * @brief The pump's turn: a STOP, the link's state and the batch the GATT
 *        callback posted.
 *
 * | Case | Result |
 * | --- | --- |
 * | the link down, the all-off writes owed, or a STOP taken in this pump (a second STOP on a STOPPED link included) | the batch in flight ends DROPPED; a posted batch ends DROPPED, n 0 |
 * | a posted batch with the STOP flag | DROPPED, n 0: its STOP latches, nothing of it runs |
 * | a posted batch while one is in flight | BUSY, n 0 |
 * | a posted batch otherwise | taken |
 *
 * @param t    The tunnel.
 * @param live The link stands and no all-off write is owed.
 * @param stop A STOP was taken since the last pump: SRV_STOP, a
 *             KEEPALIVE's STOP flag, the screen's STOP.
 * @param in   The posted batch, or NULL.
 * @param end  Receives the answers to send, in order.
 * @return The answers in end: 0 to 2.
 */
unsigned ntun_pump(ntun_t *t, bool live, bool stop, const rcnode_tun_t *in,
                   rcnode_tans_t end[2]);

/**
 * @brief Whether a request is a programming page's command that switches the
 *        session's supply on: KST's ENTER and REBOOT, HITEC's POWER, ENTER of
 *        the ESC wire and of OpenYGE.
 * @param req The request.
 * @return true for one of them.
 */
bool ntun_powers(const link_msg_t *req);

/**
 * @brief Whether the batch an exchange belongs to still stands: the
 *        exchange of a dropped batch is given up, before its send and while
 *        it waits, so it never writes the IOmcu after its DROPPED.
 * @param t   The tunnel; NULL is not.
 * @param gen The tunnel's gen when the exchange started.
 * @return true while that batch is in flight.
 */
bool ntun_live(const ntun_t *t, uint8_t gen);

/**
 * @brief Run the batch's next frame.
 * @param t   The tunnel.
 * @param ops The node's side.
 * @param end Receives the batch's answer with NTUN_END.
 * @return NTUN_IDLE, NTUN_STEP or NTUN_END.
 */
ntun_step_t ntun_work(ntun_t *t, const ntun_ops_t *ops, rcnode_tans_t *end);

/**
 * @brief Whether a central may write @p count registers from @p off on
 *        @p page through the tunnel: every register on the allowed list.
 *
 * The list, whole pages: OUTPUTS, OUTPUTS_HI, CHAN_CFG, CHAN_CFG_HI,
 * BIND_CFG, BIND_OUT, BIND, BIND_CFG_HI, BIND_OUT_HI, KST, PROG, HITEC,
 * SENSE_LIMIT, ESC_WIRE, ESC_DATA, YGE_PROG, YGE_DATA; and CONTROL
 * MOTOR_POLES (register 2).  Every other page and register is closed:
 * the node judges ARM, THROTTLE, CLEAR, PASS SOURCE, POWER, SUPPLY and the
 * channels through its own operations, and a page added later stays
 * closed until it is added here.
 *
 * @param page  The page.
 * @param off   The first register.
 * @param count The registers, 1 or more.
 * @return true when all are allowed.
 */
bool ntun_allowed(uint8_t page, uint8_t off, uint8_t count);

#ifdef __cplusplus
}
#endif
