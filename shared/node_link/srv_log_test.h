/**
 * @file
 * @brief The test seam of srv_log.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "srv_log.h"

/**
 * @brief No log, none before.
 * @param m The log; NULL does nothing.
 */
void srv_log_init(srv_log_t *m);

/**
 * @brief The level the logger follows: the running log's id, 0 for none.
 * @param m The log; NULL is 0.
 * @return The running log's id, 0 for none.
 */
uint32_t srv_log_level(const srv_log_t *m);

/**
 * @brief The node's arm state as a row writes it.
 * @param state RCNODE_SRV_SAFE to RCNODE_SRV_ARM_ASK.
 * @return SAFE, ARMING, ARMED, CONFIRM; "" past them.
 */
const char *srv_log_state(uint8_t state);
