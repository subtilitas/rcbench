/**
 * @file
 * @brief A stop the IOmcu (the RP2350 input/output microcontroller) made:
 *        the steps the panel takes for it, in their order, and the word
 *        the run log's `event` column gets.
 *
 * Three things end a run at the far end: the IOmcu refuses the ARM write
 * that keeps the bank armed, the link goes quiet, or an IOmcu appears
 * under a bank armed here.  The panel follows each one the same way: the
 * bank disarmed, the command to zero, the servo's sweep or hold let go,
 * the alert said.  Only a refusal is followed by a STATUS read, and only
 * with SETUP > PANEL > Hardware stop ON: the read comes after the outputs
 * are off, and the event is noted last.
 *
 * The word:
 *
 * | Cause | SETUP > PANEL > Hardware stop | Word |
 * | --- | --- | --- |
 * | a refusal, STATUS carrying LINK_FAULT_HEARTBEAT and not LINK_FAULT_LINK_SILENT | ON | `STOP` |
 * | a refusal, any other STATUS answer, or none | ON | `ERROR LINK` |
 * | a refusal | OFF | `ERROR LINK` |
 * | the link quiet, an IOmcu appearing under an armed bank | either | `ERROR LINK` |
 *
 * The panel cannot tell a pressed stop button from an open heartbeat wire:
 * both clear the line.  With the setting ON both log `STOP`, as the band
 * shows both as HWSTOP (ui_band_hwstop()).  With the setting OFF both log
 * `ERROR LINK`, as the band shows both as FAULT 10.  A STATUS answer that
 * carries LINK_FAULT_LINK_SILENT as well says the link went quiet at the
 * far end too, which a button does not cause: the error wins, so the
 * column never hides a link error behind an operator's stop.  A STOP or
 * error noted earlier in the run wins over all of these
 * (log_event_note(): the first one is kept).
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "log_event.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief One step of a far-end stop at the panel. */
typedef enum {
    FAR_STOP_STEP_DISARM = 0, /**< the bank disarmed here (outputs_arm())   */
    FAR_STOP_STEP_THROTTLE,   /**< the throttle command to zero             */
    FAR_STOP_STEP_LET_GO,     /**< the servo's sweep or hold let go         */
    FAR_STOP_STEP_ALERT,      /**< the alert: the IOmcu disarmed the bench  */
    FAR_STOP_STEP_STATUS,     /**< STATUS read for its fault bitmap         */
    FAR_STOP_STEP_LOG,        /**< the run's event noted (far_stop_event()) */
} far_stop_step_t;

/** @brief The most steps one far-end stop takes (far_stop_steps()). */
#define FAR_STOP_STEPS_MAX 6u

/**
 * @brief The steps of a far-end stop, in the order the control task takes
 *        them.
 *
 * Every stop: DISARM, THROTTLE, LET_GO, ALERT.  Then STATUS for a
 * @p refused with @p hw_stop, and LOG last.
 * @param refused true for the IOmcu's refusal of the ARM write; false for
 *                the link quiet and an IOmcu appearing under an armed bank.
 * @param hw_stop SETUP > PANEL > Hardware stop (SET_HW_STOP).
 * @param steps   Receives the steps; FAR_STOP_STEPS_MAX entries.  No steps
 *                for NULL.
 * @return How many steps @p steps holds: 0 for NULL, else 5 or 6.
 */
uint8_t far_stop_steps(bool refused, bool hw_stop,
                       far_stop_step_t steps[FAR_STOP_STEPS_MAX]);

/**
 * @brief The `event` word of a far-end stop: LOG_EVT_STOP for a refusal
 *        whose STATUS answer carries LINK_FAULT_HEARTBEAT without
 *        LINK_FAULT_LINK_SILENT, with @p hw_stop; else LOG_EVT_ERROR at
 *        LOG_SITE_LINK.
 * @param refused     true for the IOmcu's refusal of the ARM write.
 * @param hw_stop     SETUP > PANEL > Hardware stop (SET_HW_STOP).
 * @param status_read true when the STATUS read of the STATUS step was
 *                    answered.
 * @param faults      Its fault bitmap; ignored without @p status_read.
 * @return The event.
 */
log_event_t far_stop_event(bool refused, bool hw_stop, bool status_read,
                           uint16_t faults);

#ifdef __cplusplus
}
#endif
