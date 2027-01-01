/**
 * @file
 * @brief The words for a supply's ON that did not take, one choice for the
 *        control task, the steps of SERVO and the supplies' own holds; and
 *        the lines of the gates that ask for the supplies off.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_SUPPLY_REFUSAL_H
#define RCBENCH_SUPPLY_REFUSAL_H

#include <stdbool.h>
#include <stdint.h>

#include "supply_link.h"
#include "ui_text.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The alert of the PD mini's ON that ended or was refused.  One for
 *        the heartbeat names HWSTOP or FAULT 10, whichever the band shows
 *        (ui_band_hwstop()).
 * @param say     What supply_link_on_ended() or supply_link_refused_by()
 *                found.
 * @param hw_stop SET_HW_STOP.
 * @return The text; NULL for SUPPLY_LINK_SAY_NONE.
 */
const char *supply_refusal_pd(supply_link_say_t say, bool hw_stop);

/**
 * @brief The alert of the ports' 5V ON by the IOmcu's answer.
 * @param result PROG_SUPPLY_LINK_* or the NACK's reason
 *               (prog_supply_link_take_on_result()).
 * @param faults The STATUS page's fault bitmap at its last read.
 * @return The text; NULL for an ON that was taken, or none.
 */
const char *supply_refusal_p5(int result, uint16_t faults);

/**
 * @brief Read STATUS now.
 * @return Its fault bitmap; the last one known while it does not answer.
 */
typedef uint16_t (*supply_refusal_read_t)(void);

/**
 * @brief supply_refusal_pd() of the PD mini's events.  STATUS is read once
 *        more where the IOmcu refused the ON: the last read is up to 500ms
 *        old and may lie before the fault.
 * @param ev   SUPPLY_LINK_EV_* as supply_link_events() gave them.
 * @param read STATUS; called at most once, and for a refused ON alone.
 * @param hw_stop SET_HW_STOP.
 * @return The text; NULL for none.
 */
const char *supply_refusal_pd_now(uint16_t ev, supply_refusal_read_t read,
                                  bool hw_stop);

/**
 * @brief supply_refusal_p5() with STATUS read once more for NOT_ARMED, as
 *        supply_refusal_pd_now() reads it.
 * @param result As supply_refusal_p5()'s.
 * @param read   STATUS; called at most once, and for NOT_ARMED alone.
 * @return The text; NULL for none.
 */
const char *supply_refusal_p5_now(int result, supply_refusal_read_t read);

/**
 * @brief Whether the band shows FAULT 10: no CLEAR lifts it, and a refusal
 *        names the stop button and the wire.
 * @return true while ui_router_status() carries LINK_FAULT_HEARTBEAT.
 */
bool supply_refusal_no_beat(void);

/**
 * @brief What a servo programmer says of a refusal while
 *        supply_refusal_no_beat() holds, on a port of this bench.
 * @return The line that names HWSTOP while SETUP > PANEL's Hardware stop is
 *         ON, the one that names FAULT 10 otherwise, as the band does.
 */
ui_text_id_t supply_refusal_beat_line(void);

/** @brief The lines whose gate a supply shuts (supply_refusal_gate()). */
typedef enum {
    SUPPLY_GATE_WIFI = 0, /**< WF_NEEDS_1    */
    SUPPLY_GATE_IOMCU,    /**< UPD_CU_UNSAFE */
    SUPPLY_GATE_C6,       /**< C6_WHY_SUPPLY */
    SUPPLY_GATE_COUNT
} supply_gate_t;

/**
 * @brief A line that asks for the supplies off, naming what is on: the PD
 *        mini's output, a port's hold on it included, PROG 5V, or both.
 *        With neither on, as while ARMED alone shuts the gate, it names
 *        what the board has.  Render task only.
 * @param line Which line.
 * @return The text in the language showing, valid until the next call for
 *         the same line.
 */
const char *supply_refusal_gate(supply_gate_t line);

/**
 * @brief Whether the lines name another supply than at the last call for
 *        @p seen: a screen that shows one asks every frame and draws again.
 * @param seen What the screen last saw, the caller's own; 0 at first.
 * @return true once for each change.
 */
bool supply_refusal_gate_moved(uint8_t *seen);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_SUPPLY_REFUSAL_H */
