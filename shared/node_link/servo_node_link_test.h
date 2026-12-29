/**
 * @file
 * @brief The test seam of servo_node_link.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_node_link.h"

/**
 * @brief Clear: IDLE, nothing driven.
 * @param l The session; NULL does nothing.
 */
void snl_init(snl_t *l);

/**
 * @brief A pulse as the node's command: its share of [@p min_us,
 *        @p max_us] in 0 to RCNODE_CMD_MAX, rounded, held to the ends.
 * @param us     The pulse, µs.
 * @param min_us The range's low end, us.
 * @param max_us Its high end; not above @p min_us: 500 (the middle).
 * @return The command.
 */
uint16_t snl_us_to_cmd(uint16_t us, uint16_t min_us, uint16_t max_us);

/**
 * @brief The session's state.
 * @param l The session; NULL is SNL_IDLE.
 * @return snl_state_t.
 */
snl_state_t snl_state(const snl_t *l);

/**
 * @brief The command the output is at, 0 to RCNODE_CMD_MAX of the node
 *        channel's range, as the next CMD would carry it.
 * @param l The session; NULL reads RCNODE_CMD_NONE.
 * @return It; RCNODE_CMD_NONE without a range or before a command.
 */
uint16_t snl_output(const snl_t *l);
