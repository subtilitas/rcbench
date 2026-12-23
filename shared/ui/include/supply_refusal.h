/**
 * @file supply_refusal.h
 * @brief The words for a supply's ON that did not take, one choice for the
 *        control task, the steps of SERVO and the supplies' own holds.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_SUPPLY_REFUSAL_H
#define RCBENCH_SUPPLY_REFUSAL_H

#include <stdbool.h>
#include <stdint.h>

#include "supply_link.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The alert of the PD mini's ON that ended or was refused.
 * @param say What supply_link_on_ended() or supply_link_refused_by() found.
 * @return The text; NULL for SUPPLY_LINK_SAY_NONE.
 */
const char *supply_refusal_pd(supply_link_say_t say);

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
 * @return The text; NULL for none.
 */
const char *supply_refusal_pd_now(uint16_t ev, supply_refusal_read_t read);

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

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_SUPPLY_REFUSAL_H */
