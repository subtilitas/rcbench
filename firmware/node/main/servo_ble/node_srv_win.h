/**
 * @file
 * @brief The servo node's channel stream and the central's channel
 *        operations: RCNODE_T_SRV_WIN and RCNODE_T_SRV_PASS from the view,
 *        and the rules that take or refuse RCNODE_OP_SRV_SETMV,
 *        RCNODE_OP_SRV_SOURCE, RCNODE_OP_SRV_PEAKS and RCNODE_OP_SRV_CMD.
 *        Pure C, under the host suite (test_node_srv_win); the `srv` task
 *        (node_srv_link.c) sends the packets and writes the IOmcu.
 *
 * The stream runs on a link whose central wrote RCNODE_OP_SRV_WINREP with
 * 1 or 2 steps: RCNODE_T_SRV_WIN every 50ms or 100ms, RCNODE_T_SRV_PASS
 * every 500ms while the IOmcu serves PASS_STAT.  Both are filled from the
 * pages the poll reads (node_srv_poll.h): PASS and SENSE_WIN_A/B every
 * 50ms, PASS_STAT every 500ms.  A packet repeats a sense window the poll
 * did not read again (RCNODE_SWF_REPEAT); its own number (num) moves with
 * every packet.  The stream ends with the link.
 *
 * Who may do what (RCNODE_T_SRV_WIN's op_why on a refusal):
 *
 * | Operation | Taken | Refused |
 * | --- | --- | --- |
 * | SETMV lower or equal | the IOmcu taken: always | NO_IOMCU, NO_RAIL |
 * | SETMV higher, rail off | the link's gate (node_srv_pol_power_on()) | the gate's reason |
 * | SETMV higher, rail on or starting | the gate and RCNODE_SMV_HOLD | HOLD |
 * | SOURCE OFF | the IOmcu with PASS: always (the IOmcu itself takes it while SAFE only) | NO_IOMCU, NO_PASS |
 * | SOURCE PASS-THROUGH or BENCH | the gate, SAFE | the gate's reason, ARMED |
 * | PEAKS, the node's peaks | always | |
 * | PEAKS, the IOmcu's counts | the gate, PASS | the gate's reason, NO_PASS |
 * | CMD | the gate, CHAN_CFG and CHAN_CFG_HI read, a channel with SOURCE BENCH (or no PASS page) and a non-throttle slot bound, younger than 150ms | the gate's reason, NO_BENCH, STALE |
 *
 * The gate is SRV_POWER's ON rule (node_srv_ble_on_why()): a central
 * whose ARM was held on the node's card on this BLE link (the console's
 * keep-alive source never counts), a KEEPALIVE within 300ms without STOP,
 * the IOmcu answering, no all-off write owed.  Every OFF (SRV_POWER OFF, SOURCE OFF, a lower set point) is
 * taken without it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv.h"
#include "node_srv_grant.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Operations waiting for the `srv` task. */
#define NSW_FIFO 8u

/** @brief Packets a refused THROTTLE stays named in before an operation that
 *         ended after it takes its place. */
#define NSW_THR_KEEP 3u

/** @brief One operation waiting. */
typedef struct {
    uint8_t  op;  /**< RCNODE_OP_SRV_SETMV, _SOURCE, _PEAKS or _TRIP */
    uint8_t  a;   /**< SETMV's flags, SOURCE's source, PEAKS's bits, TRIP's channel */
    uint16_t b;   /**< SETMV's mV, SOURCE's mask, TRIP's mA */
    bool     late; /**< a STOP came after it */
    node_srv_pw_why_t gate; /**< from nsw_pop(): the gate it is judged by */
} nsw_op_t;

/** @brief The stream's and the operations' state, the `srv` task's own. */
typedef struct {
    uint8_t  steps;     /**< RCNODE_OP_SRV_WINREP's steps; 0 off */
    uint16_t num;       /**< the next packet's number */
    bool     swin_seen; /**< swin holds the last packet's window */
    uint16_t swin;      /**< it */
    bool     ka_have;   /**< a KAT taken on this link */
    uint16_t ka_ms;     /**< its clock */
    uint32_t ka_at;     /**< its arrival, ms */
    uint8_t  op_seq;    /**< operations ended */
    uint8_t  op;        /**< the last */
    uint8_t  op_res;    /**< its RCNODE_SOR_* */
    uint8_t  op_why;    /**< its RCNODE_SOY_* or NACK code */
    uint8_t  keep;      /**< packets the refused THROTTLE named is still
                             owed; 0 for none */
    bool     next;      /**< an operation ended meanwhile: next_* name it */
    uint8_t  next_op;   /**< it, named once keep is 0 */
    uint8_t  next_res;  /**< its RCNODE_SOR_* */
    uint8_t  next_why;  /**< its RCNODE_SOY_* or NACK code */
    nsw_op_t fifo[NSW_FIFO]; /**< waiting, oldest first */
    uint8_t  n;         /**< in fifo */
    uint32_t cmd_late;  /**< the last CMD older than a STOP; 0 none */
    bool     src_wait;  /**< a SOURCE ended untaken: the next waits for PASS */
    uint16_t src_gen;   /**< the view's pass_gen when it ended */
} nsw_t;

/**
 * @brief No stream, nothing waiting, no KAT.
 * @param w The state; NULL does nothing.
 */
void nsw_init(nsw_t *w);

/**
 * @brief The link ended: the stream stops, the KAT and every operation
 *        waiting go; the count of ended operations stays.
 * @param w The state; NULL does nothing.
 */
void nsw_link_end(nsw_t *w);

/**
 * @brief RCNODE_OP_SRV_WINREP: the stream's period.  A new start numbers
 *        its packets from 0.
 * @param w     The state; NULL does nothing.
 * @param steps 0 stops; 1 or 2 steps of RCNODE_SRV_WIN_MS; more is 2.
 */
void nsw_winrep(nsw_t *w, uint8_t steps);

/**
 * @brief A KAT taken: its clock is echoed from now on.
 * @param w     The state; NULL does nothing.
 * @param clock The central's clock, ms.
 * @param now   Its arrival, ms.
 */
void nsw_kat(nsw_t *w, uint16_t clock, uint32_t now);

/**
 * @brief Queue an operation.  A full queue ends it at once as
 *        RCNODE_SOR_NO_ANSWER.
 * @param w  The state; NULL does nothing.
 * @param op RCNODE_OP_SRV_SETMV, _SOURCE or _PEAKS.
 * @param a  Its byte.
 * @param b  Its 16 bits.
 * @return Whether it was queued.
 */
bool nsw_push(nsw_t *w, uint8_t op, uint8_t a, uint16_t b);

/**
 * @brief A STOP: every operation waiting is older than it, or of the same
 *        pump, and is judged as on a stopped link whatever ARM follows.
 *        What goes without the gate still goes: SOURCE OFF, a lower SETMV
 *        or TRIP, the peaks.
 * @param w       The state.
 * @param cmd_seq The number of the last CMD written, 1 the first.
 */
void nsw_stop(nsw_t *w, uint32_t cmd_seq);

/**
 * @brief The gate a CMD is judged by (nsw_judge_cmd()).
 * @param w    The state.
 * @param seq  The CMD's number.
 * @param gate The gate now.
 * @return NODE_SRV_PW_STOP when a STOP came after it, else @p gate.
 */
node_srv_pw_why_t nsw_cmd_gate(const nsw_t *w, uint32_t seq, node_srv_pw_why_t gate);

/**
 * @brief The oldest operation waiting, taken off the queue.
 * @param w    The state.
 * @param gate The gate now.
 * @param out  Receives it, its gate NODE_SRV_PW_STOP when a STOP came
 *             after it, else @p gate.
 * @return false with none waiting, or a NULL argument.
 */
bool nsw_pop(nsw_t *w, node_srv_pw_why_t gate, nsw_op_t *out);

/**
 * @brief A SOURCE write ended without its ACK (a NACK or no answer).  The
 *        IOmcu takes the 9 registers in more than one link frame, so some
 *        of them may have been taken: the view's SOURCE is not known
 *        until PASS is read again, and the next SOURCE waits for that
 *        read (nsw_waits()).
 * @param w   The state; NULL does nothing.
 * @param gen The view's pass_gen now.
 */
void nsw_source_failed(nsw_t *w, uint16_t gen);

/**
 * @brief Whether the oldest operation waits: a SOURCE after an untaken one,
 *        until PASS was read again (the view's pass_gen moved), while the
 *        IOmcu is taken and serves PASS.  The wait ends with that read.
 * @param w The state.
 * @param v The view.
 * @return true while it waits; false for NULL.
 */
bool nsw_waits(nsw_t *w, const node_srv_view_t *v);

/**
 * @brief An operation ended: op_seq moves on and the packet names it.
 *
 * The packet names one operation, the last.  A refused THROTTLE is the
 * panel's only word that its motor stands at 0, so it stays named for
 * NSW_THR_KEEP (3) packets: another operation that ends meanwhile, the last
 * of them, is named after them.  A newer verdict on the THROTTLE takes its
 * place at once.
 * @param w   The state; NULL does nothing.
 * @param op  RCNODE_OP_SRV_*.
 * @param res RCNODE_SOR_*.
 * @param why RCNODE_SOY_*, or the IOmcu's NACK code.
 */
void nsw_end(nsw_t *w, uint8_t op, uint8_t res, uint8_t why);

/**
 * @brief The channels the IOmcu counts as active: PASS-THROUGH (with
 *        PASS), a bound OUTPUTS slot, or a programming port with a
 *        function (node_srv_view.h's rule).
 * @param v The view.
 * @return Bit k for channel k; 0 before IDENTITY.
 */
uint16_t nsw_active(const node_srv_view_t *v);

/**
 * @brief Fill RCNODE_T_SRV_WIN but its header from the view.
 * @param v   The view; its IOmcu fields count only while linked and not
 *            lost.
 * @param w   The state: num, the KAT's echo, the last operation.
 * @param now The clock, ms, for the KAT's age; a KAT that came after it has
 *            age 0.
 * @param out Receives the packet; its hdr is kept.
 */
void nsw_fill_win(const node_srv_view_t *v, const nsw_t *w, uint32_t now,
                  rcnode_srv_win_t *out);

/**
 * @brief A packet went: num moves on and its window is the last.
 * @param w The state; NULL does nothing.
 * @param p The packet sent.
 */
void nsw_sent(nsw_t *w, const rcnode_srv_win_t *p);

/**
 * @brief Fill RCNODE_T_SRV_PASS but its header from the view.
 * @param v   The view.
 * @param out Receives the packet; its hdr is kept.
 * @return Whether the IOmcu serves PASS_STAT and it was read: false sends
 *         nothing.
 */
bool nsw_fill_pass(const node_srv_view_t *v, rcnode_srv_pass_t *out);

/**
 * @brief Judge a SETMV.
 * @param v    The view.
 * @param gate node_srv_pol_power_on() now.
 * @param mv   The set point, mV.
 * @param hold RCNODE_SMV_HOLD was set.
 * @return RCNODE_SOY_OK, or why not.
 */
uint8_t nsw_judge_setmv(const node_srv_view_t *v, node_srv_pw_why_t gate,
                        uint16_t mv, bool hold);

/**
 * @brief Whether the node takes RCNODE_OP_SRV_GRANT: its IOmcu is taken and
 *        serves the rail's set point (board 4, protocol 4.44).
 * @param v The view.
 * @return true when the node takes RCNODE_OP_SRV_GRANT.
 */
bool nsw_can_go(const node_srv_view_t *v);

/**
 * @brief Whether every set point of a grant is one the node would take as a
 *        SETMV with its hold now (nsw_judge_setmv()).
 * @param v    The view.
 * @param gate node_srv_pol_power_on() now.
 * @param go   The grant.
 * @return true when it would.
 */
bool nsw_go_mv_ok(const node_srv_view_t *v, node_srv_pw_why_t gate,
                  const nsg_go_t *go);

/**
 * @brief Judge a TRIP's write of a port's critical limit (POWER CRIT_MA,
 *        board 4 from 4.49).  A limit at or under the one in force (not
 *        0: 0 is the default, 4000mA) is the safe way and is taken
 *        whenever the IOmcu is; any other change asks the gate.
 * @param v    The view.
 * @param gate node_srv_pol_power_on() now.
 * @param have The limit in force is known (@p cur).
 * @param cur  The limit in force, mA.
 * @param ma   The new limit, mA; 0 the default.
 * @return RCNODE_SOY_OK, or why not.
 */
uint8_t nsw_judge_trip(const node_srv_view_t *v, node_srv_pw_why_t gate,
                       bool have, uint16_t cur, uint16_t ma);

/**
 * @brief The node's copy of POWER CRIT_MA, port by port.  Only an entry
 *        confirmed by the IOmcu counts: a read answered as data, or a
 *        write the IOmcu took.  A read that fails, a write whose result is
 *        not TAKEN, a new IDENTITY (another IOmcu, or one that restarted
 *        and set 4000mA), an IOmcu without CRIT_MA and the link's end each
 *        drop entries; a dropped entry is "not read" (0) in the report and
 *        never lets a write past the gate.
 */
typedef struct {
    uint16_t ma[RCNODE_SRV_CH]; /**< the confirmed limits, mA */
    uint16_t valid;             /**< bit k: ma[k] is confirmed */
    uint16_t id_gen;            /**< the view's id_gen they belong to */
} nsw_lim_t;

/** @brief Drop every entry.  @param c The copy. */
void nsw_lim_clear(nsw_lim_t *c);

/**
 * @brief Keep the copy to the view: every entry dropped when the IOmcu
 *        has no CRIT_MA (nsw_has_crit()) or IDENTITY was taken again.
 * @param c The copy.  @param v The view.
 */
void nsw_lim_follow(nsw_lim_t *c, const node_srv_view_t *v);

/**
 * @brief A read of CRIT_MA 0 to 8: with @p ok and every value in range,
 *        all entries confirmed; otherwise every entry dropped.
 * @param c The copy.  @param v The view, read at the request.
 * @param ok The read was answered as data.  @param regs Its registers.
 */
void nsw_lim_read(nsw_lim_t *c, const node_srv_view_t *v, bool ok,
                  const uint16_t regs[RCNODE_SRV_CH]);

/**
 * @brief A write of port @p k's CRIT_MA: TAKEN confirms @p ma (0 is
 *        4000mA); any other result drops the entry.
 * @param c The copy.  @param k The port.  @param ma The value written.
 * @param res RCNODE_SOR_* of the write.
 */
void nsw_lim_wrote(nsw_lim_t *c, unsigned k, uint16_t ma, uint8_t res);

/**
 * @brief Port @p k's confirmed limit.
 * @param c The copy.  @param k The port.
 * @param ma Receives it, 0 when not confirmed.
 * @return true when confirmed.
 */
bool nsw_lim_get(const nsw_lim_t *c, unsigned k, uint16_t *ma);

/**
 * @brief Whether the IOmcu serves POWER's RAIL_MA and CRIT_MA: board 4 at
 *        protocol 4.49 or later, POWER read since the last IDENTITY.
 * @param v The view.
 * @return true when the IOmcu serves POWER's RAIL_MA and CRIT_MA.
 */
bool nsw_has_crit(const node_srv_view_t *v);

/**
 * @brief The channels the node puts back to PASS-THROUGH while no central
 *        is linked (board 4's default, docs/Nodes-servo.md): on board 4
 *        with PASS read and its capture running, SAFE, every channel that
 *        reads BENCH.
 * @param v     The view.
 * @param ready Receives true once the answer is final: the IOmcu taken,
 *              PASS read and the node SAFE; also true on another board.
 * @return Bit k: channel k from BENCH to PASS-THROUGH; 0 when not ready.
 */
uint16_t nsw_pass_back(const node_srv_view_t *v, bool *ready);

/** @brief The shortest time between two passes of the PASS-THROUGH
 *         restore, ms: a channel whose write went unanswered is tried
 *         again this long after. */
#define NSW_BACK_RETRY_MS 500u

/**
 * @brief Board 4's PASS-THROUGH restore while no central is linked: the
 *        channels still owed.  A channel leaves it only on a confirmed
 *        outcome: PASS-THROUGH written (TAKEN), a refusal by the IOmcu
 *        (NACK, a pin a slot or a port holds), or PASS read showing it
 *        not BENCH any more (PASS-THROUGH or OFF).  An unanswered write
 *        keeps it owed.
 */
typedef struct {
    uint16_t owed;     /**< bit k: channel k's restore owed */
    bool     tried;    /**< a pass ran: last_ms holds its time */
    uint32_t last_ms;  /**< the last pass */
} nsw_back_t;

/** @brief Every channel owed: the start, and a central's link ended.
 *  @param b The restore. */
void nsw_back_arm(nsw_back_t *b);

/** @brief Nothing owed: a central keeps the node linked.
 *  @param b The restore. */
void nsw_back_stop(nsw_back_t *b);

/**
 * @brief The channels to write now: owed, reading BENCH, the node SAFE
 *        and PASS read (nsw_pass_back()), at most every NSW_BACK_RETRY_MS.
 *        Owed channels that do not read BENCH, and every channel on a
 *        board that keeps BENCH or without the capture, leave the debt.
 * @param b The restore.  @param v The view.  @param now The clock, ms.
 * @return Bit k: write channel k's SOURCE PASS-THROUGH now.
 */
uint16_t nsw_back_due(nsw_back_t *b, const node_srv_view_t *v, uint32_t now);

/**
 * @brief One channel's write ended.
 * @param b The restore.  @param k The channel.  @param res RCNODE_SOR_*.
 */
void nsw_back_result(nsw_back_t *b, unsigned k, uint8_t res);

/**
 * @brief Judge a SOURCE.
 * @param v    The view.
 * @param gate node_srv_pol_power_on() now.
 * @param src  RCNODE_SSRC_*.
 * @return RCNODE_SOY_OK, or why not.
 */
uint8_t nsw_judge_source(const node_srv_view_t *v, node_srv_pw_why_t gate,
                         uint8_t src);

/**
 * @brief Judge a PEAKS's RCNODE_SPK_COUNTS (the node's own peaks are
 *        always reset).
 * @param v    The view.
 * @param gate node_srv_pol_power_on() now.
 * @return RCNODE_SOY_OK, or why not.
 */
uint8_t nsw_judge_counts(const node_srv_view_t *v, node_srv_pw_why_t gate);

/**
 * @brief The PASS registers 0 to 8 a SOURCE writes: SOURCE as read, the
 *        channels of @p mask set to @p src.
 * @param v    The view.
 * @param src  RCNODE_SSRC_*.
 * @param mask Bit k channel k.
 * @param out  Receives RCNODE_SRV_CH registers.
 */
void nsw_source_regs(const node_srv_view_t *v, uint8_t src, uint16_t mask,
                     uint16_t *out);

/** @brief Where a channel's command goes on the IOmcu. */
typedef struct {
    uint8_t page; /**< LINK_PAGE_CHANNELS or LINK_PAGE_CHANNELS_HI */
    uint8_t reg;  /**< the register, 0 to 7 */
} nsw_cmd_at_t;

/**
 * @brief The channels a CMD may drive: SOURCE BENCH (every channel on an
 *        IOmcu without PASS) with a slot bound whose driver is not a
 *        throttle; and where each one's command goes.  None until CHAN_CFG
 *        and CHAN_CFG_HI are read: before, a PWM slot's ROLE is unknown.
 * @param v  The view.
 * @param at Receives RCNODE_SRV_CH entries; NULL is allowed.
 * @return Bit k for channel k.
 */
uint16_t nsw_cmd_channels(const node_srv_view_t *v, nsw_cmd_at_t *at);

/**
 * @brief Judge a CMD.
 * @param v       The view.
 * @param gate    node_srv_pol_power_on() now.
 * @param cmd     The commands, RCNODE_SRV_CH of them.
 * @param age_ms  Its age when its turn came, ms.
 * @param mask    Receives the channels to write; NULL is allowed.
 * @return RCNODE_SOY_OK, or why not.
 */
uint8_t nsw_judge_cmd(const node_srv_view_t *v, node_srv_pw_why_t gate,
                      const uint16_t *cmd, uint32_t age_ms, uint16_t *mask);

/**
 * @brief One request of a CMD: up to LINK_CAN_REGS_PER_FRAME (4)
 *        neighbouring registers of one page, one link frame.
 * @param ctx  nsw_cmd_send()'s @p ctx.
 * @param page LINK_PAGE_CHANNELS or LINK_PAGE_CHANNELS_HI.
 * @param off  The first register.  @param n The count, 1 to 4.
 * @param regs The values.
 * @param why  Receives the NACK's code.
 * @return RCNODE_SOR_*.
 */
typedef uint8_t (*nsw_cmd_write_t)(void *ctx, uint8_t page, uint8_t off, uint8_t n,
                                   const uint16_t *regs, uint8_t *why);

/**
 * @brief Write a judged CMD: each run of neighbouring registers on
 *        CHANNELS, then CHANNELS_HI, in requests of at most
 *        LINK_CAN_REGS_PER_FRAME (4) registers.  Before each request the
 *        CMD's age is judged again: one older than RCNODE_CMD_STALE_MS
 *        (150ms) sends nothing more and ends RCNODE_SOR_REFUSED with
 *        RCNODE_SOY_STALE.  The requests sent before stay applied.
 * @param to    nsw_cmd_channels()'s places.
 * @param mask  nsw_judge_cmd()'s channels.
 * @param cmd   The commands, RCNODE_SRV_CH of them.
 * @param at    When the CMD came, on @p now's clock.
 * @param write One request.
 * @param now   The clock, ms, read before each request.
 * @param ctx   Passed to @p write and @p now.
 * @param why   Receives RCNODE_SOY_STALE or the NACK's code.
 * @return RCNODE_SOR_TAKEN when every request was taken, else the first
 *         request's result that was not, or RCNODE_SOR_REFUSED for a CMD
 *         gone stale.
 */
uint8_t nsw_cmd_send(const nsw_cmd_at_t *to, uint16_t mask, const uint16_t *cmd,
                     uint32_t at, nsw_cmd_write_t write, uint32_t (*now)(void *ctx),
                     void *ctx, uint8_t *why);

#ifdef __cplusplus
}
#endif
