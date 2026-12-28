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

#include <stdint.h>

#include "servo_limrun.h"
#include "servo_rudder.h"
#include "servo_rudder_auto.h"
#include "servo_run_files_int.h"
#include "servo_test.h"

/** @brief RUDDER's zero and MAX as kept, whatever the source in force
 *         (servo_rudder_panel.c).  @return the zero and the MAX */
const servo_rudder_t *servo_state_rudder(void);
/** @brief TEST's run (servo_test_panel.c).  @return it, to set */
servo_test_t *servo_state_test(void);
/** @brief The limit run (servo_limit_panel.c).  @return it, to set */
servo_limrun_t *servo_state_lim(void);
/** @brief RUDDER AUTO's run (servo_rudder_auto_run.c).
 *  @return it, to set */
servo_rauto_t *servo_state_rauto(void);
/** @brief Whether RUDDER AUTO's run took its hinge line
 *         (servo_rudder_auto_run.c).  @param lined what it takes it for */
void servo_state_rauto_lined(bool lined);
/** @brief What the card writer answered for a run (servo_run_files.c).
 *  @param peek its PEEK_* slot  @return it, to set */
svs_run_file_t *servo_state_file(uint8_t peek);
/** @brief The run whose OPEN the card writer took last, as
 *         servo_screen_test_pop() keeps it.  @param peek its PEEK_* slot */
void servo_state_file_open(uint8_t peek);
