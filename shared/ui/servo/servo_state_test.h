/**
 * @file
 * @brief The test seam of the SERVO screens' state: what is static in the
 *        file that owns it, for the host tests to read and set.
 *
 * Each function is defined beside the state it gives.  Private to its
 * module, as it stands outside include/: no firmware file calls it
 * (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_rudder.h"

/** @brief RUDDER's zero and MAX as kept, whatever the source in force
 *         (servo_rudder_panel.c).  @return them */
const servo_rudder_t *servo_state_rudder(void);
