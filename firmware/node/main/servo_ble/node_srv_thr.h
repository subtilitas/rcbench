/**
 * @file
 * @brief The servo node's judgement of a central's THROTTLE
 *        (RCNODE_OP_SRV_THR, rcnode_sub.h).  Pure C, under the host suite
 *        (test_node_srv_thr); node_srv_subq.c is its glue on `srv`.
 *
 * A THROTTLE is judged when the pump takes it, in this order:
 *
 * | Check | Result |
 * | --- | --- |
 * | seq equals the last one judged on this link | a repeat: neither taken nor reported |
 * | the node is not ARMED, or its roles lack LINK_ARM_THROTTLE (LINK_ARM_ALL has it) | RCNODE_SOY_NOT_ARMED |
 * | this central's link took no hold on the node's card (ARM or ACCEPT): an ARM kept across a disconnect by the console's `srv ka on` is not its own | RCNODE_SOY_NO_PANEL |
 * | the bindings not read (IDENTITY, then OUTPUTS, OUTPUTS_HI, CHAN_CFG, CHAN_CFG_HI and PROG, each again after a tunnel WRITE to a binding page: nthr_wrote()), or mask is not exactly the outputs the IOmcu drives as throttles (throttle slots and DShot programming ports) | RCNODE_SOY_NOT_THROTTLE |
 * | the throttle aged out (node_srv_pol_t's thr_aged) and the value is not 0 | RCNODE_SOY_THR_AGED |
 * | none taken since the ARM and the value is not 0 | RCNODE_SOY_THR_FIRST: a run starts at 0 |
 * | otherwise | taken: node_srv_pol_throttle() |
 *
 * The mask check matters because the IOmcu writes one THROTTLE to every
 * channel whose role is the throttle: a central that means S3 must not
 * spin a motor on S5 that a binding added since.  The age (150ms), the
 * zero and its latch are the policy's (node_srv_policy.h).  A verdict
 * that differs from the last THROTTLE's is named once in RCNODE_T_SRV_WIN's
 * op fields (op RCNODE_OP_SRV_THR): at 20 writes a second the stream would
 * name nothing else.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The judgement's memory on one link. */
typedef struct {
    bool     have_seq; /**< a seq judged on this link */
    uint8_t  seq;      /**< the last one */
    uint8_t  last_why; /**< the last verdict, RCNODE_SOY_* */
    uint32_t run_ms;   /**< the run the last verdict was in: its ARM's time */
    uint32_t taken;    /**< THROTTLEs taken, modulo 2^32 */
    uint32_t refused;  /**< refused */
    uint32_t repeats;  /**< repeats of the last seq */
} nthr_t;

/** @brief One THROTTLE's verdict. */
typedef struct {
    uint8_t why;    /**< RCNODE_SOY_OK, _NOT_ARMED, _NO_PANEL, _NOT_THROTTLE or _THR_AGED */
    bool    take;   /**< hand the value to node_srv_pol_throttle() */
    bool    report; /**< name the verdict in RCNODE_T_SRV_WIN's op fields */
} nthr_verdict_t;

/**
 * @brief A new link: no seq judged, the last verdict OK, every count 0.
 * @param t The judgement.
 */
void nthr_init(nthr_t *t);

/**
 * @brief The outputs the node's IOmcu drives as throttles.
 * @param v     The view.
 * @param known Receives whether the bindings are read: IDENTITY taken,
 *              then OUTPUTS, OUTPUTS_HI, CHAN_CFG, CHAN_CFG_HI and PROG
 *              each read (or found absent) since, and none of them in
 *              stale_rows.
 * @return Bit k for output k (S<k+1>): throttle slots and DShot
 *         programming ports; 0 while not known.
 */
uint16_t nthr_bound(const node_srv_view_t *v, bool *known);

/**
 * @brief The rows a tunnel WRITE to @p page may change: the IOmcu's
 *        bindings.  The caller adds them to stale_rows before the write
 *        and asks for them at once (node_srv_poll_now()); a row's next
 *        read clears its bit.  Until then nthr_bound() is not known and
 *        every THROTTLE is refused.
 * @param page The page written.
 * @return Bit r for poll row r: OUTPUTS, OUTPUTS_HI, CHAN_CFG,
 *         CHAN_CFG_HI and PROG for a write to any of them or to
 *         BIND_CFG, BIND_OUT, BIND, BIND_CFG_HI or BIND_OUT_HI (a COMMIT
 *         rewrites OUTPUTS); 0 for every other page.
 */
uint32_t nthr_wrote(uint8_t page);

/**
 * @brief Judge a THROTTLE.
 * @param t The judgement.
 * @param p The policy as it stands.
 * @param v The view: the bindings.
 * @param c The write, RCNODE_OP_SRV_THR, decoded.
 * @param granted nsg_thr_ok(): no grant ended before its run did.
 * @return The refusal code and what to do, as an nthr_verdict_t.
 */
nthr_verdict_t nthr_judge(nthr_t *t, const node_srv_pol_t *p,
                          const node_srv_view_t *v, const rcnode_ctl_t *c,
                          bool granted);

#ifdef __cplusplus
}
#endif
