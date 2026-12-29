/**
 * @file
 * @brief The panel's THROTTLE and BENCH subscription to the servo node:
 *        the writes RCNODE_OP_SRV_THR and RCNODE_OP_SRV_SUB and the packet
 *        RCNODE_T_SRV_PAGE (rcnode_sub.h), for a MOTOR & ESC run on a node
 *        output.  Pure C, on the task that runs the node's controller
 *        (srv_node.h), which hands it its writes' turns and its packets.
 *
 * The rules:
 *
 * - THROTTLE: while the run drives (srv_thr_set()'s run), one write every
 *   SRV_THR_MS (50ms) with the throttle the run commands, 0 to 10000
 *   hundredths of a percent, and the outputs it drives (the node's
 *   throttle outputs, bit k S<k+1>).  seq counts up by one a write and
 *   wraps 255 to 0.  The first write of a run goes at once.
 * - Zero first: a run's THROTTLE is 0 until the node took a write of 0 in
 *   this run and the run then asks 0.  Until both, the value asked is not
 *   sent (srv_thr_waits()), so a slider moved while nothing reached the
 *   node starts no motor.  ESC STICK's throttle is a wanted first value
 *   (srv_thr_entry()): it counts once the node took the 0, without the run
 *   asking 0 again, and at a run's start only.  A THROTTLE that no write
 *   carried for RCNODE_THR_AGE_MS (150ms) closes the way again: the node
 *   holds 0 by then.
 * - The node's refusals of a THROTTLE in a run are counted (srv_thr_op()),
 *   but for an age-out's: the pair names that one (PAIR_ERR_THR_AGED).
 * - A stop (the panel stands stopped, or a STOP is owed) and the run's
 *   end make the value 0 at once: one THROTTLE of 0 is owed and goes as
 *   the next write after the controller's STOP, SAFE and OFFs, with no
 *   wait for the 50ms; no value but 0 goes while the panel is stopped.  A
 *   THROTTLE of 0 that timed out is owed again; the node writes 0 at
 *   150ms without one (RCNODE_THR_AGE_MS).
 * - BENCH subscription: while wanted (srv_thr_want()), slot
 *   SRV_THR_SLOT reads the IOmcu's BENCH page, registers 0 to 12, every
 *   50ms.  A SUB the node refuses (no card held on the link yet) is asked
 *   again SRV_THR_SUB_RETRY_MS (250ms) after the refusal, one that timed
 *   out at once; a NACK of the IOmcu ends it until it is wanted again.
 *   No longer wanted, an end (period 0) goes once.  A new link owes the
 *   SUB again; its packets are the new link's.
 * - SENSE subscription: with the BENCH one, slot SRV_THR_SENSE_SLOT reads
 *   the IOmcu's SENSE register FLAGS every 50ms, by the same rules, after
 *   the BENCH SUB: the INA228's clip bit (LINK_SN_I228_CLIPPED) beside
 *   its readings (srv_thr_clip()).
 * - While the run drives, one other write at most stands between two
 *   THROTTLEs: a THROTTLE due after another write on the link (a
 *   KEEPALIVE, a card, the tunnel, a SUB) goes before everything but
 *   STOP, SAFE and the OFFs (srv_thr_first()), and a SUB or its end that
 *   is due gets the turn only right after a THROTTLE.  On a link whose
 *   writes take 60ms two THROTTLEs are 120ms apart at most, under the
 *   node's 150ms.  A THROTTLE of 0 owed never gives way.
 * - The BENCH registers (srv_thr_bench()) come from the last DATA packet
 *   of the slot, with their age: the time since the packet arrived plus
 *   the node's age_ms in it.
 *
 * Times are unsigned differences of a free-running 32-bit ms clock.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rcnode.h"
#include "rcnode_sub.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Times and the slot. @{ */
#define SRV_THR_MS            50u /**< a THROTTLE this often while the run drives */
#define SRV_THR_SUB_RETRY_MS 250u /**< a refused SUB is asked again after this */
#define SRV_THR_SLOT           0u /**< the BENCH page's slot */
#define SRV_THR_PERIOD         1u /**< its period, steps of 50ms */
#define SRV_THR_SENSE_SLOT     1u /**< the SENSE FLAGS register's slot */
/** @} */

/** @brief Where the BENCH subscription stands on this link. */
typedef enum {
    SRV_SUB_OFF = 0, /**< not wanted, none running */
    SRV_SUB_OWED,    /**< wanted, its SUB owed */
    SRV_SUB_SENT,    /**< its SUB in flight */
    SRV_SUB_ON,      /**< taken: packets come */
    SRV_SUB_REFUSED, /**< the node refused it: asked again after 250ms */
    SRV_SUB_NACK,    /**< the IOmcu refused the read: ended */
    SRV_SUB_END,     /**< not wanted: its end owed */
} srv_sub_st_t;

/** @brief The writer.  Its members are private but for the tests. */
typedef struct {
    bool     run;       /**< the run drives the node's throttle */
    uint16_t mask;      /**< the outputs it drives, bit k S<k+1> */
    uint16_t thr;       /**< the THROTTLE it commands, 0 to RCNODE_THR_MAX */
    bool     entry;     /**< it is a wanted first value (srv_thr_entry()) */
    bool     zero_ok;   /**< the node took a 0 in this run */
    bool     open;      /**< the value commanded goes; else 0 */
    bool     opened;    /**< open once in this run: entry counts no more */
    bool     ok_any;    /**< a THROTTLE of this run reached the node */
    uint32_t ok_ms;     /**< when the last one did */
    bool     op_known;  /**< op_seq holds a value */
    uint8_t  op_seq;    /**< the stream's op_seq as last seen */
    uint32_t refusals;  /**< THROTTLEs of a run the node refused, counted */
    bool     stopped;   /**< the panel stands stopped or a STOP is owed */
    bool     any;       /**< a THROTTLE went on this link */
    uint8_t  seq;       /**< the last THROTTLE's seq */
    uint32_t sent_ms;   /**< when it went */
    uint16_t last;      /**< its value */
    uint16_t last_mask; /**< its outputs */
    bool     zero_due;  /**< a THROTTLE of 0 is owed at once */
    uint8_t  wr_op;     /**< this writer's write in flight, 0 none */
    uint16_t wr_thr;    /**< its THROTTLE */
    bool     thr_last;  /**< the link's last write was this writer's
                             THROTTLE (srv_thr_other()) */
    uint32_t thrs;      /**< THROTTLE writes handed over, counted */
    uint32_t zeros;     /**< of them with 0 */
    bool     want;      /**< the BENCH subscription is wanted */
    uint8_t  sub;       /**< srv_sub_st_t */
    uint32_t sub_ms;    /**< when it was refused */
    uint8_t  why;       /**< the last refusal's RCNODE_SOY_* or NACK code */
    bool     have_page; /**< page holds a DATA packet of this link */
    rcnode_page_t page; /**< it */
    uint32_t page_ms;   /**< its arrival */
    uint32_t pages;     /**< DATA packets taken, counted */
    uint8_t  sense;     /**< srv_sub_st_t of the SENSE slot */
    uint32_t sense_ms;  /**< when it was refused */
    uint8_t  wr_slot;   /**< the slot of the SUB in flight */
    bool     have_sense; /**< sense_flags holds a DATA packet of this link */
    uint16_t sense_flags; /**< its SENSE FLAGS */
    uint32_t sense_at;  /**< its arrival */
    uint16_t sense_age; /**< its age_ms */
} srv_thr_t;

/** @brief Clear: no run, nothing wanted.  @param t NULL does nothing. */
void srv_thr_init(srv_thr_t *t);

/**
 * @brief The link came up or ended: no THROTTLE or packet of it counts on
 *        the next; the SUB is owed again while wanted.
 * @param t  The writer; NULL does nothing.
 * @param up Whether it came up.
 */
void srv_thr_link(srv_thr_t *t, bool up);

/**
 * @brief The run, once a pass: whether it drives the node's throttle, the
 *        outputs and the value.  A run that ends owes a THROTTLE of 0.
 * @param t    The writer; NULL does nothing.
 * @param run  It drives.
 * @param mask Its outputs, bit k S<k+1>; 0 is no run.
 * @param thr  Its THROTTLE; over RCNODE_THR_MAX reads RCNODE_THR_MAX.
 */
void srv_thr_set(srv_thr_t *t, bool run, uint16_t mask, uint16_t thr);

/**
 * @brief Whether the run's THROTTLE is a wanted first value, ESC STICK's
 *        entry position, and not a slider's.  Before srv_thr_set().
 * @param t     The writer; NULL does nothing.
 * @param entry It is.
 */
void srv_thr_entry(srv_thr_t *t, bool entry);

/**
 * @brief Whether the run asks a THROTTLE that is not sent yet: 0 goes until
 *        the run asked 0 once (the zero-first rule).  A wanted first value
 *        on its way (srv_thr_entry()) is none.
 * @param t The writer.
 * @return true when the run asks a THROTTLE that is not sent yet.
 */
bool srv_thr_waits(const srv_thr_t *t);

/**
 * @brief The stream's last operation, once a pass: a refused SRV_THR that
 *        came in the run counts (refusals), unless its reason is the
 *        age-out (RCNODE_SOY_THR_AGED).
 * @param t       The writer; NULL does nothing.
 * @param seq     RCNODE_T_SRV_WIN's op_seq.
 * @param op      Its op.
 * @param res     Its op_res.
 * @param why     Its op_why.
 */
void srv_thr_op(srv_thr_t *t, uint8_t seq, uint8_t op, uint8_t res,
                uint8_t why);

/**
 * @brief The panel stands stopped, or a STOP is owed: the value is 0 at
 *        once.
 * @param t       The writer; NULL does nothing.
 * @param stopped Whether it does.
 */
void srv_thr_panel(srv_thr_t *t, bool stopped);

/**
 * @brief Whether the BENCH subscription is wanted.
 * @param t    The writer; NULL does nothing.
 * @param want Whether it is.
 */
void srv_thr_want(srv_thr_t *t, bool want);

/**
 * @brief Whether a write of this writer is due now.
 * @param t      The writer; NULL is false.
 * @param now_ms The clock, ms.
 * @return true when srv_thr_build() has one.
 */
bool srv_thr_due(const srv_thr_t *t, uint32_t now_ms);

/**
 * @brief Whether the run's THROTTLE (or a 0 owed) is due and another write
 *        went on the link since the last one: it then goes before every
 *        write but STOP, SAFE and the OFFs, so at most one other write
 *        stands between two THROTTLEs while the run drives.
 * @param t      The writer; NULL is false.
 * @param now_ms The clock, ms.
 * @return true when the run's THROTTLE (or a 0 owed) is due and another write
 *         went on the link since the last one.
 */
bool srv_thr_first(const srv_thr_t *t, uint32_t now_ms);

/**
 * @brief Another write than this writer's went on the link (a KEEPALIVE,
 *        a card, a channel write, LANG, the tunnel).
 * @param t The writer; NULL does nothing.
 */
void srv_thr_other(srv_thr_t *t);

/**
 * @brief The write due now, in its order: a THROTTLE of 0 owed, a
 *        THROTTLE of the run, the SUB or its end.
 * @param t      The writer; NULL is false.
 * @param now_ms The clock, ms.
 * @param w      Receives the write, cleared first.
 * @return true when there is one; the caller hands it to the central and
 *         then calls srv_thr_sent().
 */
bool srv_thr_build(const srv_thr_t *t, uint32_t now_ms, rcnode_ctl_t *w);

/**
 * @brief The write srv_thr_build() gave went to the central.
 * @param t      The writer; NULL does nothing.
 * @param w      The write.
 * @param now_ms The clock, ms.
 */
void srv_thr_sent(srv_thr_t *t, const rcnode_ctl_t *w, uint32_t now_ms);

/**
 * @brief This writer's write in flight ended.
 * @param t      The writer; NULL does nothing.
 * @param ok     The node acknowledged it.
 * @param status The central's status for a failure: 0xFFFF a timeout.
 * @param now_ms The clock, ms.
 */
void srv_thr_written(srv_thr_t *t, bool ok, uint16_t status, uint32_t now_ms);

/**
 * @brief Whether a write in flight is this writer's.
 * @param t  The writer; NULL is false.
 * @param op The op in flight.
 * @return true for its THROTTLE or SUB.
 */
bool srv_thr_owns(const srv_thr_t *t, uint8_t op);

/**
 * @brief A RCNODE_T_SRV_PAGE packet of this link.
 * @param t      The writer; NULL does nothing.
 * @param p      The packet, decoded.
 * @param now_ms Its arrival, ms.
 */
void srv_thr_page(srv_thr_t *t, const rcnode_page_t *p, uint32_t now_ms);

/**
 * @brief The INA228's clip bit from the last SENSE FLAGS packet.
 * @param t       The writer; NULL is false.
 * @param now_ms  The clock, ms.
 * @param clipped Receives LINK_SN_I228_CLIPPED; NULL writes none.
 * @param age_ms  Receives its age: since the packet plus its age_ms; NULL
 *                writes none.
 * @return true with a packet of SENSE FLAGS.
 */
bool srv_thr_clip(const srv_thr_t *t, uint32_t now_ms, bool *clipped,
                  uint32_t *age_ms);

/**
 * @brief The BENCH registers of the last DATA packet.
 * @param t      The writer; NULL is false.
 * @param now_ms The clock, ms.
 * @param regs   Receives LINK_BN_COUNT registers; NULL writes none.
 * @param age_ms Receives their age: since the packet plus its age_ms;
 *               NULL writes none.
 * @return true with a packet of the BENCH page, registers 0 to 12.
 */
bool srv_thr_bench(const srv_thr_t *t, uint32_t now_ms, uint16_t *regs,
                   uint32_t *age_ms);

#ifdef __cplusplus
}
#endif
