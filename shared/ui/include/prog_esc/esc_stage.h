/**
 * @file
 * @brief Where an ESC session stands, over the signal wire
 *        (esc_wire_panel.h) and over YGE's telemetry wire (yge_panel.h).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_ESC_STAGE_H
#define RCBENCH_ESC_STAGE_H

/** @brief Where the session is. */
typedef enum {
    ESC_STAGE_CONNECT = 0, /**< nothing held: the values, CONNECT             */
    ESC_STAGE_ENTERING,    /**< OPEN to the first read                        */
    ESC_STAGE_HAND,        /**< BY HAND: connect the power                    */
    ESC_STAGE_SESSION,     /**< the ESC answered: tabs and rows               */
    ESC_STAGE_RUNNING,     /**< a read, a write or a leave runs               */
    ESC_STAGE_STOPPED,     /**< a stop or a fault stands                      */
    ESC_STAGE_OTHER,       /**< another writer holds the pin                  */
    ESC_STAGE_NOT_BACK,    /**< the output did not take the pin back          */
    ESC_STAGE_PIN_HELD,    /**< OPEN, no stop, no flow: ENTER again or PIN BACK */
} esc_stage_t;

#endif /* RCBENCH_ESC_STAGE_H */
