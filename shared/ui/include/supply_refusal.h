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
 * @brief Whether the band shows FAULT 10: no CLEAR lifts it, and a refusal
 *        names the stop button and the wire.
 * @return true while ui_router_status() carries LINK_FAULT_HEARTBEAT.
 */
bool supply_refusal_no_beat(void);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_SUPPLY_REFUSAL_H */
