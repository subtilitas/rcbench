/**
 * @file
 * @brief Programming on board 4's servo rail: a KST, Hitec, ESC wire or
 *        YGE session's supply is the rsn9 rail controller's converter
 *        (rsn9_rail.h) through port k's switch.
 *
 * Board 3 feeds a session from the PD mini through the master rail switch
 * and port k's switch (prog_rail.h).  Board 4 has no master switch: the
 * converter is the rail.  This module keeps prog_rail.h's session state
 * (prog_rail_t) and every rule that reads only the POWER page:
 * prog_rail_connect(), prog_rail_connect_mask(), prog_rail_open_ok(),
 * prog_rail_claim(), prog_rail_write(), prog_rail_off() and the write hold
 * of prog_rail_tell() are called as they are.  The parts that read or move
 * the PD mini on board 3 read and move the converter here:
 *
 *   - The supply's voltage is the converter's set point, RAIL_MV of the
 *     POWER page (rsn9_prog_io_t.set_mv), clamped to 800mV .. 8400mV
 *     (RSN9_SET_MIN_MV, RSN9_SET_MAX_MV).  The controller clamps REF to
 *     063Fh on top (rule F13).
 *   - The supply is on while the page drives the rail (RAIL 1, or a port
 *     held on for a write).  A session's ON from RAIL 0 sets RAIL 1 with
 *     every port off: the controller runs its start (F11), with every
 *     start-up test on the first start after its init (F7 to F9, the port
 *     check), and port k follows only once RAIL reads the set point.
 *   - Port k is switched by the page's PORT_WANT bit k, which drives the
 *     controller's port enable (rsn9_rail_port_enable()).
 *   - "Fresh samples of the supply's output" are the controller's RAIL
 *     readings, one a controller step (rsn9_prog_io_t.samples).  A sample
 *     is in the band when the controller is in RUN, holds the set point
 *     (set_mv and run_mv both at the voltage) and RAIL reads from
 *     PROG_RAIL_UNDER_MV under to PROG_RAIL_OVER_MV over it.  The settle
 *     window, the skipped first sample, the gap and the wait are
 *     prog_rail.h's (PROG_RAIL_SETTLE_MS, PROG_RAIL_SKIP_SAMPLES,
 *     PROG_RAIL_SAMPLE_GAP_MS, PROG_RAIL_WAIT_MS).
 *   - An ON is refused by every rule of prog_rail_judge() first, then
 *     with PROG_RAIL_CONTROLLER while the controller cannot start
 *     (rsn9_power_refusal(): no port switches, a start-up test failed, a
 *     console test run, a failure no OFF has cleared); the controller's
 *     reason is returned with it.
 *   - The session's current limit is not applied: the converter's
 *     IOUT_LIMIT and port k's INA3221 critical limit (CRIT_MA, RSN9_CRIT_MA by default) stand,
 *     and the view reports that critical limit as set_ma.  The view
 *     reports no input voltage: the buck-boost converter needs no
 *     headroom under VIN.
 *   - The panel's SUPPLY OFF that the session holds (supply_page_t.sticky)
 *     is the panel's OFF of port k: it goes through prog_rail_write() as a
 *     PORT_WANT without bit k, so a running write keeps port k on as for
 *     the panel's POWER OFF, and the session's ON stands refused until it
 *     lets go.
 *
 * Board 3's other rules hold unchanged: an OFF is always taken and acts
 * on port k only with the switches; a voltage other than the set point
 * switches every other port off first and keeps them off until the
 * session lets go; a voltage is never raised under a powered port k; a
 * pending ON that does not see the voltage within PROG_RAIL_WAIT_MS is
 * refused and, when it moved the set point, switches the rail off.
 *
 * Pure logic, host-tested in test_rsn9_prog against the controller over
 * the board model of rsn9_fake.h.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RSN9_PROG_H
#define RSN9_PROG_H

#include <stdbool.h>
#include <stdint.h>

#include "power_page.h"
#include "prog_rail.h"
#include "rsn9_rail.h"
#include "supply_page.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Board 4's side of a session, read fresh before each call. */
typedef struct {
    power_page_t        *pg;      /**< the POWER page, registers 0 to 5     */
    const supply_page_t *sp;      /**< the SUPPLY page: the panel's OFF of it
                                       the session holds stands           */
    uint16_t            *set_mv;  /**< RAIL_MV: the set point the page
                                       drives the controller at, mV       */
    rsn9_status_t        st;      /**< the controller's report             */
    uint16_t             samples; /**< RAIL readings the controller has
                                       taken, modulo 65536                */
    uint16_t             settling; /**< bit k while port k waits after the
                                       session's own OFF for a settled
                                       reading under RSN9_BEC_MV: an ON
                                       waits and is not refused for BEC */
    uint16_t             live;    /**< bit k when that wait ended without
                                       one: the ON is refused, REASON
                                       PORT STILL LIVE                    */
} rsn9_prog_io_t;

/**
 * @brief A session's voltage as the converter takes it.
 *
 * @param mv The voltage asked, mV.
 * @return   @p mv clamped to RSN9_SET_MIN_MV .. RSN9_SET_MAX_MV.
 */
uint16_t rsn9_prog_mv(uint16_t mv);

/**
 * @brief Every rule of a session's ON: prog_rail_judge(), then the
 *        controller's refusal of a start.
 *
 * @param r   The session's state.
 * @param io  Board 4's side.
 * @param ctx What the ON is judged against.
 * @param why Receives the controller's reason for PROG_RAIL_CONTROLLER,
 *            RSN9_R_NONE otherwise; may be NULL.
 * @return    PROG_RAIL_OK, or the first rule that refuses; PROG_RAIL_PORT
 *            for a NULL argument.
 */
prog_rail_refusal_t rsn9_prog_judge(const prog_rail_t *r,
                                    const rsn9_prog_io_t *io,
                                    const prog_rail_ctx_t *ctx,
                                    rsn9_reason_t *why);

/**
 * @brief The supply as the session sees it: the converter through port
 *        k's switch.
 *
 * online is always true.  asked_on: the page drives the rail and port k
 * is on or waits.  on: asked on, port k on in the page and driven by the
 * controller, the controller in RUN and RAIL no more than
 * PROG_RAIL_OVER_MV over the set point.  off: not waiting, and the rail
 * not driven and under RSN9_RAIL_OFF_MV, or port k off in the page (the
 * caller passes the page to the controller at once, whose port enable
 * drops at once).  latched: the session's OFF or the SUPPLY page's held
 * OFF stands, POWER's TRIPPED stands, or the controller cannot start.
 *
 * @param r   The session's state.
 * @param io  Board 4's side.
 * @param out Takes it; nothing for a NULL argument.
 */
void rsn9_prog_view(const prog_rail_t *r, const rsn9_prog_io_t *io,
                    supply_port_view_t *out);

/**
 * @brief The session's request.
 *
 * @param r   The session's state.
 * @param io  Board 4's side; RAIL_MV and the page are changed here, the
 *            caller drives the controller from them.
 * @param on  true for ON.
 * @param mv  The voltage for ON, mV; clamped (rsn9_prog_mv()).
 * @param ctx What the ON is judged against.
 * @param now The clock, ms: a pending ON's wait counts from here.
 * @param why Receives the controller's reason when it refuses the ON,
 *            RSN9_R_NONE otherwise; may be NULL.
 * @return    true when taken, port k on or pending; an OFF always is
 *            (without a port it switches nothing) and ends a pending ON;
 *            false for a NULL argument.
 */
bool rsn9_prog_set(prog_rail_t *r, rsn9_prog_io_t *io, bool on, uint16_t mv,
                   const prog_rail_ctx_t *ctx, uint32_t now,
                   rsn9_reason_t *why);

/**
 * @brief The session's hold and write (prog_rail_tell()), after every page
 *        write that can move them and once a pass; then the SUPPLY page's
 *        held OFF as the panel's OFF of port k, and a pending ON judged:
 *        port k on once the converter reads the voltage and every rule
 *        still holds, refused at PROG_RAIL_WAIT_MS.
 *
 * @param r       The session's state; nothing for NULL.
 * @param io      Board 4's side; nothing for NULL.
 * @param held    A session holds the port's supply.
 * @param writing It writes to the servo's memory.
 * @param ctx     What a pending ON and the OFF are judged against; NULL
 *                leaves both waiting.
 * @param now     The clock, ms.
 */
void rsn9_prog_tell(prog_rail_t *r, rsn9_prog_io_t *io, bool held,
                    bool writing, const prog_rail_ctx_t *ctx, uint32_t now);

/**
 * @brief Whether a session's request started the rail: the page drove no
 *        rail before it and drives one after a taken ON.
 *
 * @param was   power_rail_driven() before the request.
 * @param taken rsn9_prog_set() took the request.
 * @param on    The request was an ON.
 * @param pg    The POWER page after it.
 * @return      true then; false for a NULL page.
 */
bool rsn9_prog_started(bool was, bool taken, bool on, const power_page_t *pg);

/**
 * @brief Whether a rail start a session's ON began is still under way:
 *        the session holds its output, the page drives the rail, and the
 *        controller has not reached RUN or FAULT yet.
 *
 * @param started The session's ON started the rail (rsn9_prog_started()).
 * @param held    A session holds its output's supply.
 * @param driven  power_rail_driven() of the POWER page.
 * @param s       The controller's state.
 * @return        true then; the caller clears its flag on false.
 */
bool rsn9_prog_start_runs(bool started, bool held, bool driven,
                          rsn9_state_t s);

/**
 * @brief Whether a lost heartbeat is the controller's own F8 pause inside
 *        the start that the holding session's ON began.  Only then may the
 *        session's port step take the heartbeat as live.  The link
 *        failsafe, a trip and a heartbeat lost outside that F8 are judged
 *        as they are; a STOP inside it cannot be told from the pause and
 *        reaches the session when F8 ends (at most 800ms, the rail under
 *        1.0V meanwhile).
 *
 * @param started The session's ON started the rail, still under way
 *                (rsn9_prog_start_runs()).
 * @param held    A session holds its output's supply.
 * @param s       The controller's state.
 * @return        true in F8 of that start.
 */
bool rsn9_prog_own_pause(bool started, bool held, rsn9_state_t s);

/**
 * @brief The throttle outputs a session's rules and the per-pass hold
 *        judge: every one, except the output an ESC wire or YGE session
 *        holds as its target.  The session holds the target's generator,
 *        so no throttle pulse reaches it while it is held.
 *
 * @param throttle  power_throttle(): bit k for a throttle output k.
 * @param k         The session's output, or PROG_RAIL_NO_PORT.
 * @param esc_held  An ESC wire or YGE session holds output @p k.
 * @return          @p throttle without bit k while held.
 */
uint16_t rsn9_prog_throttle(uint16_t throttle, int k, bool esc_held);

/**
 * @brief Whether the panel's OFF of the rail reaches the controller now:
 *        not while a session's write holds the rail driven
 *        (power_page_t.held_on).  A held OFF reaches it when the hold ends,
 *        SUPPLY_PAGE_WRITE_WAIT_MS after the OFF at most, as the page
 *        stops driving the rail.
 *
 * @param pg The POWER page after the OFF was taken.
 * @return   true when the controller is to be told the OFF now.
 */
bool rsn9_prog_off_now(const power_page_t *pg);

/**
 * @brief Whether a panel's POWER write would switch on a port whose BEC
 *        bit is set (power_page_t.bec, board 4's BEC check): a new
 *        PORT_WANT bit, or RAIL 1 with the bit kept.
 *
 * @param pg  The POWER page before the write.
 * @param off First register.
 * @param n   Registers of 0 to 5.
 * @param in  The values.
 * @return    true when refused; false for a NULL argument.
 */
bool rsn9_prog_bec_refuses(const power_page_t *pg, uint8_t off, uint8_t n,
                           const uint16_t *in);

#ifdef __cplusplus
}
#endif

#endif /* RSN9_PROG_H */
