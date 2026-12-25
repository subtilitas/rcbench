/**
 * @file
 * @brief The automatic servo test's words: the CSV header, the phase and abort
 *        names, and the line formats of the TXT report (servo_report.c).
 *
 * Every string the run writes or the SERVO screen shows about it is an
 * entry of ui_text.def (shared/text), with its English and its German;
 * k_str is the English column, and ui_text.c makes the other languages'
 * tables of the same entries.  The report is written in the language of
 * the table the run was started with, and the CSV always in English,
 * because tools read it by its words.  A report is UTF-8, as the table's
 * strings are.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_str.h"
#include "servo_test.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

/** @brief The servo test's words in English, from ui_text.def. */
static const char *const k_str[SERVO_STR_COUNT] = {
/// @cond X_MACRO
#define UI_SERVO_TEXT(id, en, de) [id] = (en),
#include "ui_text.def"
/// @endcond
};

/** @brief The count of UI_SERVO_TEXT entries in ui_text.def. */
enum {
    k_str_entries = 0 /**< 0 and one + 1 an entry */
/// @cond X_MACRO
/* A term of the sum, not an expression of its own. */
/* NOLINTNEXTLINE(bugprone-macro-parentheses) */
#define UI_SERVO_TEXT(id, en, de) + 1
#include "ui_text.def"
/// @endcond
};

/* An ID without an entry would read as "" with no error.  A duplicate
 * entry fails the host suite's and the IOmcu's builds (-Wextra turns on
 * -Woverride-init). */
_Static_assert((int)k_str_entries == (int)SERVO_STR_COUNT,
               "every SERVO_STR_ ID has one UI_SERVO_TEXT entry");

const char *servo_str_in(const char *const *table, servo_str_t id)
{
    if ((unsigned)id >= (unsigned)SERVO_STR_COUNT) {
        return "";
    }
    if (table != NULL && table[id] != NULL) {
        return table[id];
    }
    return (k_str[id] != NULL) ? k_str[id] : "";
}

const char *servo_str(servo_str_t id)
{
    return servo_str_in(NULL, id);
}

servo_str_t servo_test_phase_str(servo_test_phase_t ph)
{
    if ((unsigned)ph > (unsigned)SERVO_TEST_PH_HOLD) {
        return SERVO_STR_PHASE_NONE;
    }
    return (servo_str_t)(SERVO_STR_PHASE_NONE + (int)ph);
}

servo_str_t servo_test_abort_str(servo_test_abort_t why)
{
    if ((unsigned)why >= (unsigned)SERVO_TEST_AB_COUNT) {
        return SERVO_STR_AB_NONE;
    }
    return (servo_str_t)(SERVO_STR_AB_NONE + (int)why);
}

bool servo_test_abort_error(servo_test_abort_t why)
{
    switch (why) {
    case SERVO_TEST_AB_SUPPLY_LOST:
    case SERVO_TEST_AB_TRIPPED:
    case SERVO_TEST_AB_STALE:
    case SERVO_TEST_AB_NOT_ON:
    case SERVO_TEST_AB_SET_NOT_TAKEN:
    case SERVO_TEST_AB_CAP:
    case SERVO_TEST_AB_STALL:
    case SERVO_TEST_AB_CC:
    case SERVO_TEST_AB_WIN_STALE:
    case SERVO_TEST_AB_INA_RESET:
    case SERVO_TEST_AB_INA_SILENT:
    case SERVO_TEST_AB_INA_NO_WINDOW:
    case SERVO_TEST_AB_INA_SETUP:
    case SERVO_TEST_AB_INA_METER:
    case SERVO_TEST_AB_ENC_SILENT:
    case SERVO_TEST_AB_ENC_GAPS:
    case SERVO_TEST_AB_IMU_SILENT:
    case SERVO_TEST_AB_IMU_GAPS:
    case SERVO_TEST_AB_NODE_SILENT:
    case SERVO_TEST_AB_NODE_GAPS:
    case SERVO_TEST_AB_SNODE_LOST:
    case SERVO_TEST_AB_SNODE_LATE:
    case SERVO_TEST_AB_SNODE_LEFT:
    case SERVO_TEST_AB_SNODE_STALL:
    case SERVO_TEST_AB_SNODE_SESSION:
    case SERVO_TEST_AB_SNODE_RANGE:
    case SERVO_TEST_AB_SNODE_ERROR:
    case SERVO_TEST_AB_SNODE_STOP:
        return true;
    default:
        return false;
    }
}

servo_test_abort_t servo_test_angle_abort(bool imu, bool twice)
{
    if (imu) {
        return twice ? SERVO_TEST_AB_IMU_GAPS : SERVO_TEST_AB_IMU_SILENT;
    }
    return twice ? SERVO_TEST_AB_ENC_GAPS : SERVO_TEST_AB_ENC_SILENT;
}

servo_test_abort_t servo_test_source_abort(bool imu, bool node, bool twice)
{
    if (imu && node) {
        return twice ? SERVO_TEST_AB_NODE_GAPS : SERVO_TEST_AB_NODE_SILENT;
    }
    return servo_test_angle_abort(imu, twice);
}

servo_str_t servo_test_verdict_str(servo_test_verdict_t v)
{
    switch (v) {
    case SERVO_TEST_PASS: return SERVO_STR_PASS;
    case SERVO_TEST_FAIL: return SERVO_STR_FAIL;
    case SERVO_TEST_NOT_MEASURABLE: return SERVO_STR_NOT_MEASURABLE;
    default:              return SERVO_STR_ABORTED;
    }
}

/**
 * @brief The string that names why a run would not start.
 *  *
 *  * @param why The reason.
 *  * @return The string id; SERVO_STR_START_OK for a reason out of range.
 */
static servo_str_t servo_test_start_str(servo_test_start_t why)
{
    if ((unsigned)why > (unsigned)SERVO_TEST_START_BAD_ENDS) {
        return SERVO_STR_START_OK;
    }
    return (servo_str_t)(SERVO_STR_START_OK + (int)why);
}

const char *servo_test_phase_name(servo_test_phase_t ph)
{
    return servo_str(servo_test_phase_str(ph));
}

servo_str_t servo_test_why_str(const servo_test_t *t)
{
    return servo_test_abort_str(t->error != SERVO_TEST_AB_NONE ? t->error
                                                               : t->why);
}

const char *servo_test_abort_name(servo_test_abort_t why)
{
    return servo_str(servo_test_abort_str(why));
}

void servo_run_end_word(char *cell, size_t n, const char *word)
{
    const size_t used = strlen(cell);
    const size_t need = used + strlen(word) + sizeof("&" SERVO_RUN_END_KEY);
    if (need <= SERVO_RUN_INFO_MAX && need <= n) {
        snprintf(&cell[used], n - used, "%s" SERVO_RUN_END_KEY "%s",
                 used != 0u ? "&" : "", word);
    }
}

const char *servo_test_verdict_name(servo_test_verdict_t v)
{
    return servo_str(servo_test_verdict_str(v));
}

const char *servo_test_start_name(servo_test_start_t why)
{
    return servo_str(servo_test_start_str(why));
}

/** @brief The columns every run has, the encoder's, and the meter's: the last
 * group follows whatever is before it, so a column of an older file keeps
 * its place. */
#define CSV_BASE  "time (s);test;step;phase;command (us);position (us);" \
                  "set (V);voltage (V);limit (A);current (A);power (W);" \
                  "mode;travel (ms)"
/** @brief The encoder's three columns, with an angle source only: the
 *         angle, the travel time from it and the length of a gap of the
 *         source. */
#define CSV_ENC   ";angle (deg);travel angle (ms);angle gap (ms)"
/** @brief The angle source's column, with an angle source only: after the
 *         meter's, so every column of a file without it keeps its place. */
#define CSV_SRC   ";angle source"
/** @brief The meter's columns, after the angle source's. */
#define CSV_METER ";meter;window;current max (A);current min (A);" \
                  "voltage min (V);clipped"
/** @brief The last column: the run's description on the first data row
 *         (log_info.h). */
#define CSV_INFO  ";info"

const char *servo_test_csv_header(void)
{
    return CSV_BASE CSV_METER CSV_INFO;
}

const char *servo_test_csv_header_enc(void)
{
    return CSV_BASE CSV_ENC CSV_METER CSV_SRC CSV_INFO;
}

const char *servo_test_meter_word(uint8_t kind)
{
    switch ((servo_test_meter_kind_t)kind) {
    case SERVO_TEST_METER_INA3221: return "INA3221";
    case SERVO_TEST_METER_MODEL:   return "MODEL";
    default:                       return "PDMINI";
    }
}
