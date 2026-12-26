/**
 * @file servo_node_ready.h
 * @brief LIVE, SWEEP and RUDDER with a servo node port as the target: the
 *        READY rows that name the node's rail and the port, the PORT row's
 *        tap that asks SOURCE BENCH, and the rail's reading from the node.
 *        The SERVO screen's own; servo_drive_ready.c and
 *        servo_screen_link.c call it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "servo_ready_int.h"

/* Last: the layout macros of the headers it includes have short names. */
#include "servo_screen_core_int.h"

/** @brief Which row has what keeps a node port from ARM: one row, whatever
 *         follows from it. */
typedef enum {
    NODE_CAUSE_NONE = 0, /**< nothing does                               */
    NODE_CAUSE_PORT,     /**< PORT: no node, no stream, no channel       */
    NODE_CAUSE_RAIL,     /**< NODE RAIL: the rail or the port's switch off */
} node_cause_t;

/** @brief The cause on node port @p k now.  @param k the port, 1 to 9
 *  @return it */
node_cause_t node_ready_cause(unsigned k);

/**
 * @brief The PORT row for a node target: the port's compact name and OUT
 *        (`NODE S3 1500us`, `NODE S3 --us` stale), or why it takes no
 *        command yet (servo_node_drive_check()).
 * @param r The row.
 * @return false for a local target: the row is the caller's.
 */
bool node_ready_port_row(rdy_row_t *r);

/**
 * @brief The SUPPLY row for a node target: the node's rail and the port's
 *        switch (`ON 6.00V`, `OFF`, `S3 OFF`); ARM switches neither.
 * @param r The row.
 * @return false for a local target: the row is the caller's.
 */
bool node_ready_supply_row(rdy_row_t *r);

/**
 * @brief A tap on the PORT row of a node target whose SOURCE is not BENCH,
 *        on a SAFE bench: SOURCE BENCH asked.
 * @return true when it was asked; false leaves the tap to the caller.
 */
bool node_ready_port_tap(void);

/**
 * @brief The rail's reading for a node target: the port's mean current and
 *        voltage from the node's channel stream, not ok when stale.
 * @param r Receives it.
 * @return false for a local target: @p r untouched.
 */
bool node_ready_rail(rail_t *r);
