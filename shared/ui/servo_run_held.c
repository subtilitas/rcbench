/**
 * @file
 * @brief The words for the values a failed run left in the servo
 *        (servo_run_held_text()): LIMIT RUN's card and a caller of
 *        servo_run.h say the same.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>

#include "servo_limrun.h"
/* Before servo_run.h: ui_theme.h's UI_TEXT comes after ui_text.h's. */
#include "ui_text.h"
#include "servo_run.h"

bool servo_run_held_text(const servo_run_held_t *h, servo_run_held_line_t line,
                         char *buf, size_t n)
{
    buf[0] = '\0';
    if (!h->on) {
        return false;
    }
    switch (line) {
    case SERVO_RUN_HELD_VALUES:
        if (h->was[0] == h->now[0] && h->was[1] == h->now[1]) {
            return false;
        }
        snprintf(buf, n, TR(SV_LIM_SET), (unsigned)h->was[SERVO_LIMRUN_LEFT],
                 (unsigned)h->now[SERVO_LIMRUN_LEFT],
                 (unsigned)h->was[SERVO_LIMRUN_RIGHT],
                 (unsigned)h->now[SERVO_LIMRUN_RIGHT]);
        return true;
    case SERVO_RUN_HELD_PULSES:
        if (!h->pulses) {
            return false;
        }
        snprintf(buf, n, TR(SV_LIM_HELD_PULSES), (unsigned)h->pulse_was[0],
                 (unsigned)h->pulse_was[1], (unsigned)h->pulse_now[0],
                 (unsigned)h->pulse_now[1]);
        return true;
    case SERVO_RUN_HELD_RECORD:
        if (h->record[0] == '\0') {
            return false;
        }
        snprintf(buf, n, TR(SV_LIM_RECORD), h->record);
        return true;
    default:
        break;
    }
    snprintf(buf, n, TR(SV_LIM_HELD_RESTORE),
             h->family == (uint8_t)SERVO_LIMRUN_FAM_KST ? TR(SVH_KST)
                                                        : TR(SVH_HITEC));
    return true;
}
