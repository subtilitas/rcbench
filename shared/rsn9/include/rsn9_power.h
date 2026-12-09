/**
 * @file
 * @brief Board 4's POWER page beside its rail controller: the registers 6
 *        to 12 of link_pages_power.h from the controller's report, what
 *        trips the page, what refuses RAIL 1, and the heartbeat pause
 *        request of rule F8 as the display reads it.
 *
 * The IOmcu's rsn9 image (firmware/iomcu/src/iomcu_rsn9.c) keeps the page's
 * own rules (power_page.h) and drives the controller from them; these are
 * the parts that read the controller.  Pure C, host-tested in
 * test_rsn9_power.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RSN9_POWER_H
#define RSN9_POWER_H

#include <stdbool.h>
#include <stdint.h>

#include "rsn9_rail.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Board 4's own registers: LINK_PW_RAIL_MV to LINK_PW_CHECK. */
#define RSN9_POWER_EXTRA 7u

/**
 * @brief Registers LINK_PW_RAIL_MV to LINK_PW_CHECK.
 * @param st     the controller's report
 * @param set_mv the set point the page holds, mV
 * @param kept   the failure kept since the last taken RAIL 1
 * @param pause  HB_PAUSE as rsn9_power_pause_reg() makes it
 * @param out    receives RSN9_POWER_EXTRA registers
 */
void rsn9_power_regs(const rsn9_status_t *st, uint16_t set_mv,
                     rsn9_reason_t kept, uint16_t pause, uint16_t *out);

/**
 * @brief FITTED: the ports the port check found once it has run, else
 *        every port with SW_FITTED low and none with it high.
 * @param st the controller's report
 * @return bit k for port k
 */
uint16_t rsn9_power_fitted(const rsn9_status_t *st);

/**
 * @brief Whether RAIL 1 is refused, and why: no port switches (SW_FITTED
 *        high, or the port check found none), a failed start-up test
 *        that holds the controller, a console test run under way
 *        (RSN9_R_TEST_RUNNING), or a failure no OFF has cleared yet
 *        (the controller in FAULT: its reason).
 * @param st the controller's report
 * @return RSN9_R_NONE when RAIL 1 may be taken
 */
rsn9_reason_t rsn9_power_refusal(const rsn9_status_t *st);

/** @brief How the IOmcu applies a POWER write on board 4
 *         (rsn9_power_plan()). */
typedef struct {
    bool     off_first; /**< RAIL 0 leads the write: the rail goes off and the
                             OFF reaches the controller (a test run ends, a
                             failure that does not hold clears), whatever
                             the answer */
    uint8_t  nack;      /**< 0, or the refusal returned after off_first */
    uint8_t  page_n;    /**< registers of 0 to 5 for power_write(), from off */
    bool     set_mv;    /**< RAIL_MV is written: take mv when power_write()
                             takes the rest */
    uint16_t mv;        /**< the RAIL_MV written */
} rsn9_power_plan_t;

/**
 * @brief Judge a POWER write on board 4 before anything is applied.  A
 *        write that starts with RAIL 0 is off first, as power_write()
 *        promises: the OFF holds even when another register refuses the
 *        write (READ_ONLY for registers 7 to 12, BAD_VALUE for RAIL_MV out
 *        of range or a refused RAIL 1, BAD_RANGE past the page).
 * @param off first register
 * @param n   registers
 * @param in  values
 * @param st  the controller's report
 * @param on  RAIL as the page holds it
 * @param p   receives the plan
 */
void rsn9_power_plan(uint8_t off, uint8_t n, const uint16_t *in,
                     const rsn9_status_t *st, bool on, rsn9_power_plan_t *p);

/**
 * @brief TRIPPED bits for a step of the controller: a FAULT entered while
 *        the page asked for the rail.  LINK_PW_TRIP_RAIL, and for a
 *        critical alert LINK_PW_TRIP_CRIT_N with the port's flag bit.
 * @param was       the state before the step
 * @param st        the report after it
 * @param requested the page asked for the rail
 * @return the bits; 0 for no trip
 */
uint16_t rsn9_power_trip(rsn9_state_t was, const rsn9_status_t *st,
                         bool requested);

/**
 * @brief HB_PAUSE for a request: the sequence's low 4 bits in 15-12, the
 *        pause in 11-0, capped at LINK_PW_PAUSE_MAX_MS.
 * @param seq requests made since the start
 * @param ms  the pause asked, ms
 * @return the register
 */
uint16_t rsn9_power_pause_reg(uint16_t seq, uint16_t ms);

/**
 * @brief Whether a set point is one RAIL_MV takes.
 * @param mv the value written
 * @return true from LINK_PW_MV_MIN to LINK_PW_MV_MAX
 */
bool rsn9_power_mv_ok(uint16_t mv);

/**
 * @brief Whether the controller is in a start, a start-up test or HOLD:
 *        no flash window then, since a window drops RAIL_EN and a test
 *        would read that as its own block.
 * @param s the state
 * @return true in ACK, RAMP, F7, F8, F9A, F9B, PORTS and HOLD
 */
bool rsn9_power_busy(rsn9_state_t s);

/**
 * @brief Whether the loss of the heartbeat is the controller's own: in
 *        F8 it pauses the heartbeat itself, and the bench's gate stays
 *        off the rail until the test ends.
 * @param s the state
 * @return true in F8
 */
bool rsn9_power_own_pause(rsn9_state_t s);

#ifdef __cplusplus
}
#endif

#endif /* RSN9_POWER_H */
