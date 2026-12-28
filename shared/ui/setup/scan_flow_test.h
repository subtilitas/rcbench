/**
 * @file
 * @brief The test seam of scan_flow.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "scan_flow.h"

/**
 * @brief Frame task: run one line now.
 * @param line     The line without its CR LF; NULL counts as "".
 * @param too_long The scanner cut it at SERVO_SCAN_LINE_MAX.
 * @param now_ms   The millisecond clock.
 * @return false when the screen on top takes no line (the splash, an
 *         update); else true, with scan_flow_last() saying what it did.
 */
bool scan_flow_line(const char *line, bool too_long, uint32_t now_ms);

/**
 * @brief What the last line taken did.
 * @return SERVO_SCAN_REPEAT before the first.
 */
servo_scan_t scan_flow_last(void);

/**
 * @brief Forget the mailbox, the hook, the pending answer and the last
 *        result; the host suite's start of a case.
 */
void scan_flow_reset(void);
