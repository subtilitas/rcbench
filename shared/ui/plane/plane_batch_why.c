/**
 * @file
 * @brief Why a servo of a batch has no pass, in words: one table from the
 *        number the batch's file keeps to a short line and to what to check.
 *        RESULT, LOOK and the END show the same, after a restart too.  See
 *        plane_batch_int.h.
 *
 * test/tools/test_servo_run_codes.py holds the table to the numbers of
 * servo_run.h and plane_batch_file.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>

#include "plane_batch_int.h"
#include "port_name.h"
#include "prog_choice.h"
#include "ui_board.h"

/** @brief A reason's words. */
typedef struct {
    uint16_t code;   /**< servo_run_code_t or plane_why_t */
    uint16_t what;   /**< ui_text_id_t: what happened     */
    uint16_t check;  /**< ui_text_id_t: what to check     */
} why_t;

/** @brief Every number, in rising order. */
static const why_t k_why[] = {
    { SERVO_RUN_C_STOP, TX_PBW_STOP, TX_PBC_AGAIN },
    { SERVO_RUN_C_LEFT, TX_PBW_LEFT, TX_PBC_STAY },
    { SERVO_RUN_C_SETTINGS, TX_PBW_SETTINGS, TX_PBC_AGAIN },
    { SERVO_RUN_C_DECLINED, TX_PBW_DECLINED, TX_PBC_AGAIN },
    { SERVO_RUN_C_NO_ANSWER, TX_PBW_NO_ANSWER, TX_PBC_AGAIN },
    { SERVO_RUN_C_BENCH_STOP, TX_PBW_BENCH_STOP, TX_PBC_AGAIN },
    { SERVO_RUN_C_DISARMED, TX_PBW_DISARMED, TX_PBC_AGAIN },
    { SERVO_RUN_C_LINK, TX_PBW_LINK, TX_PBC_LINK },
    { SERVO_RUN_C_TOUCH, TX_PBW_TOUCH, TX_PBC_AGAIN },
    { SERVO_RUN_C_NO_SWITCH, TX_PBW_NO_SWITCH, TX_PBC_LINK },
    { SERVO_RUN_C_FAULT, TX_PBW_FAULT, TX_PBC_LINK },
    { SERVO_RUN_C_SUPPLY_LOST, TX_PBW_SUPPLY_LOST, TX_PBC_SUPPLY },
    { SERVO_RUN_C_SUPPLY_TRIP, TX_PBW_SUPPLY_TRIP, TX_PBC_SHORT },
    { SERVO_RUN_C_SUPPLY_OFF, TX_PBW_SUPPLY_OFF, TX_PBC_SUPPLY },
    { SERVO_RUN_C_SUPPLY_STALE, TX_PBW_SUPPLY_STALE, TX_PBC_SUPPLY },
    { SERVO_RUN_C_SUPPLY_NOT_ON, TX_PBW_SUPPLY_NOT_ON, TX_PBC_SUPPLY },
    { SERVO_RUN_C_SUPPLY_SET, TX_PBW_SUPPLY_SET, TX_PBC_SUPPLY },
    { SERVO_RUN_C_SUPPLY_CAP, TX_PBW_SUPPLY_CAP, TX_PBC_SET },
    { SERVO_RUN_C_SUPPLY_CC, TX_PBW_SUPPLY_CC, TX_PBC_SHORT },
    { SERVO_RUN_C_SUPPLY_CHANGED, TX_PBW_SUPPLY_CHANGED, TX_PBC_SUPPLY },
    { SERVO_RUN_C_RAIL_LOW, TX_PBW_RAIL_LOW, TX_PBC_SUPPLY },
    { SERVO_RUN_C_METER_STALE, TX_PBW_METER_STALE, TX_PBC_METER },
    { SERVO_RUN_C_METER_RESET, TX_PBW_METER_RESET, TX_PBC_METER },
    { SERVO_RUN_C_METER_SILENT, TX_PBW_METER_SILENT, TX_PBC_METER },
    { SERVO_RUN_C_METER_EMPTY, TX_PBW_METER_EMPTY, TX_PBC_METER },
    { SERVO_RUN_C_METER_SETUP, TX_PBW_METER_SETUP, TX_PBC_METER },
    { SERVO_RUN_C_METER_OTHER, TX_PBW_METER_OTHER, TX_PBC_METER },
    { SERVO_RUN_C_AS5600_SILENT, TX_PBW_AS5600_SILENT, TX_PBC_SENSOR },
    { SERVO_RUN_C_AS5600_GAPS, TX_PBW_AS5600_GAPS, TX_PBC_SENSOR },
    { SERVO_RUN_C_IMU_SILENT, TX_PBW_IMU_SILENT, TX_PBC_SENSOR },
    { SERVO_RUN_C_IMU_GAPS, TX_PBW_IMU_GAPS, TX_PBC_SENSOR },
    { SERVO_RUN_C_ANGLE_SILENT, TX_PBW_ANGLE_SILENT, TX_PBC_ANGLE },
    { SERVO_RUN_C_ANGLE_GAPS, TX_PBW_ANGLE_GAPS, TX_PBC_ANGLE },
    { SERVO_RUN_C_ANGLE_LOST, TX_PBW_ANGLE_LOST, TX_PBC_ANGLE },
    { SERVO_RUN_C_NODE_LOST, TX_PBW_NODE_LOST, TX_PBC_SNODE },
    { SERVO_RUN_C_NODE_LATE, TX_PBW_NODE_LATE, TX_PBC_SNODE },
    { SERVO_RUN_C_NODE_LEFT, TX_PBW_NODE_LEFT, TX_PBC_SNODE2 },
    { SERVO_RUN_C_NODE_STALL, TX_PBW_NODE_STALL, TX_PBC_BLOCK },
    { SERVO_RUN_C_NODE_SESSION, TX_PBW_NODE_SESSION, TX_PBC_SNODE },
    { SERVO_RUN_C_NODE_RANGE, TX_PBW_NODE_RANGE, TX_PBC_SNODE2 },
    { SERVO_RUN_C_NODE_TRIP, TX_PBW_NODE_TRIP, TX_PBC_SHORT },
    { SERVO_RUN_C_NODE_RAIL, TX_PBW_NODE_RAIL, TX_PBC_SNODE2 },
    { SERVO_RUN_C_NODE_PREP, TX_PBW_NODE_PREP, TX_PBC_SNODE },
    { SERVO_RUN_C_NODE_CARD, TX_PBW_NODE_CARD, TX_PBC_SNODE2 },
    { SERVO_RUN_C_NODE_CMD, TX_PBW_NODE_CMD, TX_PBC_SNODE },
    { SERVO_RUN_C_NODE_SAFE, TX_PBW_NODE_SAFE, TX_PBC_AGAIN },
    { SERVO_RUN_C_NODE_ERROR, TX_PBW_NODE_ERROR, TX_PBC_SNODE2 },
    { SERVO_RUN_C_NODE_ARM, TX_PBW_NODE_ARM, TX_PBC_SNODE },
    { SERVO_RUN_C_NODE_STOP, TX_PBW_NODE_STOP, TX_PBC_AGAIN },
    { SERVO_RUN_C_PROG, TX_PBW_PROG, TX_PBC_PLUG },
    { SERVO_RUN_C_NO_SERVO, TX_PBW_NO_SERVO, TX_PBC_PLUG },
    { SERVO_RUN_C_WRITE, TX_PBW_WRITE, TX_PBC_WRITE },
    { SERVO_RUN_C_WRITE_CAP, TX_PBW_WRITE_CAP, TX_PBC_LINKAGE },
    { SERVO_RUN_C_OTHER_VALUES, TX_PBW_OTHER_VALUES, TX_PBC_WRITE },
    { SERVO_RUN_C_MAPPING, TX_PBW_MAPPING, TX_PBC_NODEON },
    { SERVO_RUN_C_RESERVE, TX_PBW_RESERVE, TX_PBC_PLUG },
    { SERVO_RUN_C_CURRENT, TX_PBW_CURRENT, TX_PBC_BLOCK },
    { SERVO_RUN_C_CLIPPED, TX_PBW_CLIPPED, TX_PBC_BLOCK },
    { SERVO_RUN_C_STALL, TX_PBW_STALL, TX_PBC_BLOCK },
    { SERVO_RUN_C_BINDS, TX_PBW_BINDS, TX_PBC_LINKAGE },
    { SERVO_RUN_C_NOT_STILL, TX_PBW_NOT_STILL, TX_PBC_NODEON },
    { SERVO_RUN_C_NOT_AT_REST, TX_PBW_NOT_AT_REST, TX_PBC_BLOCK },
    { SERVO_RUN_C_SEARCH_LONG, TX_PBW_SEARCH_LONG, TX_PBC_BLOCK },
    { SERVO_RUN_C_SMALLEST, TX_PBW_SMALLEST, TX_PBC_LINKAGE },
    { SERVO_RUN_C_STILL_BINDS, TX_PBW_STILL_BINDS, TX_PBC_LINKAGE },
    { SERVO_RUN_C_NO_STOP, TX_PBW_NO_STOP, TX_PBC_LINKAGE },
    { SERVO_RUN_C_BEFORE_NEUTRAL, TX_PBW_BEFORE_NEUTRAL, TX_PBC_LINKAGE },
    { SERVO_RUN_C_NEUTRAL, TX_PBW_NEUTRAL, TX_PBC_NEUTRAL },
    { SERVO_RUN_C_RANGE, TX_PBW_RANGE, TX_PBC_PULSE },
    { SERVO_RUN_C_REGISTER, TX_PBW_REGISTER, TX_PBC_HORN },
    { SERVO_RUN_C_NO_EFFECT, TX_PBW_NO_EFFECT, TX_PBC_NODEON },
    { SERVO_RUN_C_VALUE_FAR, TX_PBW_VALUE_FAR, TX_PBC_NODEON },
    { SERVO_RUN_C_VERIFY, TX_PBW_VERIFY, TX_PBC_NODEON },
    { SERVO_RUN_C_STOP_SHORT, TX_PBW_STOP_SHORT, TX_PBC_LINKAGE },
    { SERVO_RUN_C_LIMITS, TX_PBW_LIMITS, TX_PBC_REPORT },
    { SERVO_RUN_C_NOT_SEEN, TX_PBW_NOT_SEEN, TX_PBC_PLUGIN },
    { SERVO_RUN_C_LOADED, TX_PBW_LOADED, TX_PBC_BLOCK },
    { SERVO_RUN_C_AT_CENTER, TX_PBW_AT_CENTER, TX_PBC_LINKAGE },
    { SERVO_RUN_C_END_NEAR, TX_PBW_END_NEAR, TX_PBC_CHOICE },
    { SERVO_RUN_C_ROOM, TX_PBW_W_HINGE_STEEP, TX_PBC_STEEP },
    { SERVO_RUN_C_NEW_CENTER, TX_PBW_NEW_CENTER, TX_PBC_NEW_CENTER },
    { SERVO_RUN_C_NARROW, TX_PBW_NARROW, TX_PBC_LINKAGE },
    { SERVO_RUN_C_REFUSED, TX_PBW_REFUSED, TX_PBC_READY },
    { SERVO_RUN_C_START_PWM, TX_PBW_START_PWM, TX_PBC_PORT },
    { SERVO_RUN_C_START_5V, TX_PBW_START_5V, TX_PBC_SUPPLY },
    { SERVO_RUN_C_START_PD, TX_PBW_START_PD, TX_PBC_SUPPLY },
    { SERVO_RUN_C_START_ARM, TX_PBW_START_ARM, TX_PBC_LINK },
    { SERVO_RUN_C_START_RUN, TX_PBW_START_RUN, TX_PBC_AGAIN },
    { SERVO_RUN_C_START_FAILSAFE, TX_PBW_START_FAILSAFE, TX_PBC_FAILSAFE },
    { PLANE_WHY_MOVE_SMALL, TX_PBW_W_MOVE_SMALL, TX_PBC_NODEON },
    { PLANE_WHY_MOVE_AXIS, TX_PBW_W_MOVE_AXIS, TX_PBC_TURNED },
    { PLANE_WHY_MOVE_WAY, TX_PBW_W_MOVE_WAY, TX_PBC_WRONG },
    { PLANE_WHY_NO_LINE, TX_PBW_W_NO_LINE, TX_PBC_AGAIN },
    { PLANE_WHY_NO_MOVE, TX_PBW_W_NO_MOVE, TX_PBC_PLUGIN },
    { PLANE_WHY_NO_PROG, TX_PBW_W_NO_PROG, TX_PBC_NOPROG },
    { PLANE_WHY_HINGE_STEEP, TX_PBW_W_HINGE_STEEP, TX_PBC_STEEP },
    { PLANE_WHY_NODE_ASKEW, TX_PBW_W_NODE_ASKEW, TX_PBC_ASKEW },
};

/**
 * @brief A number's row; NULL for one without words.
 * @param code The reason's number, a servo_run_code_t or plane_why_t.
 * @return The row, or NULL for a number without words
 */
static const why_t *find(uint16_t code)
{
    for (size_t i = 0u; i < sizeof(k_why) / sizeof(k_why[0]); ++i) {
        if (k_why[i].code == code) {
            return &k_why[i];
        }
    }
    return NULL;
}

const char *pb_why_what(uint16_t code)
{
    const why_t *w = find(code);
    return (w != NULL) ? ui_tr((ui_text_id_t)w->what) : "";
}

const char *pb_why_row(const plane_row_t *r, char *buf, size_t n)
{
    const unsigned a = r->left_pct[0], b = r->left_pct[1];
    if (r->code != (uint16_t)SERVO_RUN_C_END_NEAR || (a == 0u && b == 0u)) {
        return pb_why_what(r->code);
    }
    if (a != 0u && b != 0u) {
        (void)snprintf(buf, n, TR(PBW_BOTH_LEFT), a - 1u, b - 1u);
    } else {
        (void)snprintf(buf, n, TR(PBW_ONE_LEFT),
                       a != 0u ? TR(LR_LOW_END) : TR(LR_HIGH_END),
                       (a != 0u ? a : b) - 1u);
    }
    return buf;
}

const char *pb_why_check(uint16_t code)
{
    const why_t *w = find(code);
    if (code == (uint16_t)SERVO_RUN_C_VERIFY && pb.b.key < PLANE_KEYS
        && pb_row_now()->center_was_dus != 0u) {
        return TR(PBC_CENTER_SET);  /* FINE CENTER's: see fill_row() */
    }
    return (w != NULL) ? ui_tr((ui_text_id_t)w->check) : "";
}

const char *pb_why_check_at(uint16_t code, unsigned port, bool node, char *buf,
                            size_t n)
{
    /* A servo in another slot of J1 has the 5V of all of them, no pulse. */
    char name[12];
    if (node || !port_name_place(ui_board(), prog_choice_gpio(port), name,
                                 sizeof(name))) {
        return pb_why_check(code);
    }
    switch (code) {
    case SERVO_RUN_C_NOT_SEEN:
        (void)snprintf(buf, n, TR(PBC_J1_PLUGIN), name);
        break;
    case SERVO_RUN_C_NO_SERVO:
        (void)snprintf(buf, n, TR(PBC_J1_PLUG), name);
        break;
    case PLANE_WHY_MOVE_SMALL:
        (void)snprintf(buf, n, TR(PBC_J1_NODEON), name);
        break;
    default:
        return pb_why_check(code);
    }
    return buf;
}
