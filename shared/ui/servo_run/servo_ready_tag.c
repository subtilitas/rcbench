/**
 * @file
 * @brief The tags of a READY card's rows: what a row shows for a gate's
 *        text that is longer than its 20 cells.
 *
 * One table (k_tags) for every READY card and for PLANE's: ready_tag()
 * gives a text's tag, ready_set_why() puts it on a row and keeps the whole
 * text in the row's `why` for the alert band and a tap.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "prog5v_box.h"
#include "prog_choice.h"
#include "ui_text.h"

/* Last: its macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_ready_int.h"
#include "servo_screen_layout_int.h"

/* ------------------------------------------------------------- the tags */

/**
 * @brief Whether @p why is the carrier's input supply read low
 *        (prog5v_box_input_why()), and its volts and tenths.
 * @param why a gate text
 * @param v receives the volts and the tenths
 * @return true when @p why is the carrier's input supply read low
 *         (prog5v_box_input_why()), and its volts and tenths
 */
static bool p5_in_nums(const char *why, unsigned v[2])
{
    if (!prog5v_box_input_is(why)) {
        return false;
    }
    const unsigned mv = prog5v_box_input_low_mv();
    v[0] = mv / 1000u;
    v[1] = (mv % 1000u) / 100u;
    return true;
}

/**
 * @brief The carrier's input tag: `INPUT 5.1V < 15V`.
 * @param b receives it
 * @param n its size
 * @param v the volts and the tenths
 */
static void p5_in_tag(char *b, size_t n, const unsigned v[2])
{
    snprintf(b, n, TR(P5_IN_TAG), v[0], v[1], prog5v_box_input_need_v());
}

/**
 * @brief The Hitec range's tag: `NEEDS 850-2150us`.
 * @param b receives it
 * @param n its size
 * @param v the lower and the upper pulse, us
 */
static void hitec_tag(char *b, size_t n, const unsigned v[2])
{
    snprintf(b, n, TR(RDY_TAG_HITEC_RANGE), v[0], v[1]);
}

/**
 * @brief RUDDER AUTO's frame-rate tag: `NEEDS 301Hz`.
 * @param b receives it
 * @param n its size
 * @param v the rate, Hz, and 0
 */
static void rate_tag(char *b, size_t n, const unsigned v[2])
{
    snprintf(b, n, TR(RDY_TAG_RATE), v[0]);
}

/** @brief A UI_TEXT gate text and its tag. */
#define TAG_UI(full, tag) \
    { RDY_TXT_UI, TX_##full, TX_##tag, { 0, 0 }, NULL, NULL }
/** @brief A servo text of the gate and its tag. */
#define TAG_SV(full, tag) \
    { RDY_TXT_SERVO, SERVO_STR_##full, TX_##tag, { 0, 0 }, NULL, NULL }

/** @brief A line built from a UI_TEXT format, wherever it is kept, and its
 *         tag. */
#define TAG_LINE(full, tag) \
    { RDY_TXT_LINE, TX_##full, TX_##tag, { 0, 0 }, NULL, NULL }

/** @brief Every gate text a READY row can show that is longer than
 *         READY_VALUE_CELLS in a language, and the tag the row shows. */
static const rdy_tag_t k_tags[] = {
    TAG_SV(START_PROG_5V, RDY_TAG_5V_OFF),
    TAG_SV(START_TEST_RUNS, RDY_TAG_TEST_RUNS),
    TAG_SV(START_BUSY, RDY_TAG_BUSY),
    TAG_SV(START_PROG_STEPS, RDY_TAG_FIXED_5V),
    TAG_SV(START_NO_SUPPLY, RDY_TAG_NO_ANSWER),
    TAG_SV(START_ABOVE_CAP, RDY_TAG_STEP_CAP),
    TAG_UI(RA_PROG_PORT, PRR_NO_PORT),
    TAG_UI(SV_LIM_PROG_PORT, PRR_NO_PORT),
    TAG_UI(KP_NEED_TARGET_2, PRR_NO_PORT),
    TAG_UI(PC_NEED_PORT_2, PRR_NO_PORT),    /* the same on a carrier */
    TAG_UI(SV_TARGET_UNREAD, RDY_TAG_PINS_UNREAD),
    TAG_UI(SV_LIM_INA_SETUP, RDY_TAG_INA_SETUP),
    TAG_UI(SV_LIM_INA_OFFLINE, RDY_TAG_INA_OFFLINE),
    TAG_UI(SV_LIM_INA_NO_WIN, RDY_TAG_INA_NO_WIN),
    TAG_UI(SV_LIM_INA_SETTLES, RDY_TAG_INA_SETTLES),
    TAG_UI(OUT_PORT_HELD, RDY_TAG_SERVO_PROG),
    TAG_UI(SUP_HELD_REFUSED, RDY_TAG_SERVO_PROG),
    TAG_UI(ALERT_ARM_PROG, RDY_TAG_SERVO_PROG),
    TAG_UI(SUP_HELD_REFUSED_ESC, RDY_TAG_ESC_PROG),
    TAG_UI(ALERT_ARM_ESC, RDY_TAG_ESC_PROG),
    TAG_UI(SV_LIM_PWM_SAFE, RDY_TAG_WAIT_SAFE),
    TAG_UI(SV_LIM_PWM_OFF, RDY_TAG_PWM_OFF),
    TAG_UI(SV_LIM_PWM_OFF_ARMED, RDY_TAG_PWM_DISARM),
    TAG_UI(RA_RANGE, RDY_TAG_RANGE),
    TAG_UI(RA_RANGE_HIGH, RDY_TAG_RANGE_HIGH),
    TAG_UI(RA_RANGE_LOW, RDY_TAG_RANGE_LOW),
    TAG_UI(SV_LIM_REFUSED, RDY_TAG_CENTER),
    TAG_UI(SV_LIM_PROG_BUSY, RDY_TAG_NOT_PWM),
    TAG_UI(HP_NEED_PD_C, RDY_TAG_NEEDS_PD),
    TAG_UI(KP_R_NO_PIN, RDY_TAG_NO_PIN),
    TAG_UI(SV_LIM_PROG_PD_OFF, RDY_TAG_PD_OFF),
    TAG_UI(SV_LIM_PROG_RAIL, RDY_TAG_BELOW_4V8),
    TAG_UI(SV_LIM_RAIL_LOW, RDY_TAG_BELOW_3V),
    TAG_UI(SV_RUN_PD_5V, RDY_TAG_PD_5V),
    TAG_UI(SV_LIM_PROG_NO_PD, RDY_TAG_NO_PD),
    TAG_UI(TST_RAIL_FED, RDY_FED),
    TAG_UI(P5_LOCKED, RDY_TAG_LOCKED), TAG_UI(P5_NOT_READ, RDY_TAG_P5_UNREAD),
    TAG_UI(RA_IMU_YAW, RDY_TAG_YAW),
    TAG_UI(RA_NODE_UNLINKED, RDY_TAG_NODE_UNLINKED),
    TAG_UI(RA_NODE_STEEP, RDY_TAG_HINGE),
    TAG_UI(RA_NODE_UNCAL, RDY_TAG_NODE_UNCAL),
    TAG_UI(RA_NODE_BAT, RDY_TAG_NODE_BAT),
    TAG_UI(RA_NODE_WARM, RDY_TAG_NODE_WARM),
    TAG_UI(RA_NO_ANGLE, RDY_TAG_NO_READING),
    TAG_UI(RA_NO_ZERO, RDY_TAG_NO_ZERO),
    /* A servo node port's lines, by its programmer (prog_node.c), its
     * drive (servo_node_drive.c, servo_node_target.c), its runs
     * (servo_node_runs.c) and SERVO NODE's TEST (srvn_test_report.c); the
     * receiver's pass-through (rx_pass_map.c). */
    TAG_LINE(SV_CUT_WRITE, RDY_TAG_CUT_WRITE),
    /* A programming port without its pulse (servo_run_port_refusal()). */
    TAG_LINE(PC_SLICE, RDY_TAG_SLICE),
    TAG_LINE(PC_NO_PIN, RDY_TAG_NO_PIN),
    /* An ask for its PIN or FUNC that waits (prog_choice_no_session()). */
    TAG_LINE(OUT_PORT_WAIT_READ, RDY_TAG_PINS_UNREAD),
    TAG_LINE(OUT_PORT_WAIT_KST, RDY_TAG_SERVO_PROG),
    TAG_LINE(OUT_PORT_WAIT_HITEC, RDY_TAG_SERVO_PROG),
    TAG_LINE(OUT_PORT_WAIT_ESC, RDY_TAG_ESC_PROG),
    TAG_LINE(OUT_PORT_WAIT_TEST, RDY_TAG_TEST_RUNS),
    TAG_LINE(OUT_PORT_ASK_WAIT, RDY_TAG_WAIT_SAFE),
    TAG_LINE(PC_NOT_PWM, RDY_TAG_FN_PWM),
    TAG_LINE(PC_REFUSED, RDY_TAG_REFUSED),
    TAG_UI(PC_OLD_IOMCU, RDY_TAG_OLD_IOMCU),
    TAG_UI(PC_OLD_IOMCU_RBMOD, RDY_TAG_OLD_IOMCU),
    /* KST's and HITEC's own reasons against a CONNECT. */
    TAG_LINE(OUT_PORT_NOT_READ, RDY_TAG_PINS_UNREAD),
    TAG_LINE(KP_NEED_TARGET, PRR_NO_PORT),
    TAG_LINE(KP_ST_DOWN, RDY_TAG_NO_LINK),
    TAG_LINE(KP_ST_NO_PAGE, RDY_TAG_OLD_IOMCU),
    TAG_LINE(HP_NO_PAGE, RDY_TAG_OLD_IOMCU),
    TAG_LINE(KP_STATE_SYNC, RDY_TAG_SYNC),
    TAG_LINE(HP_HELD_OTHER, RDY_TAG_PORT_HELD),
    TAG_LINE(HP_STOP_LATCHED, RDY_TAG_STOP),
    TAG_LINE(KP_M_NEED_DISARM, RDY_TAG_BENCH_ARMED),
    TAG_LINE(HP_RX_PENDING, RDY_TAG_RX_MODE),
    TAG_LINE(KP_M_SUPPLY_CAPS, RDY_TAG_SUPPLY_CAPS),
    TAG_LINE(KP_R_SUPPLY_LOW, RDY_TAG_BELOW_4V8),
    TAG_LINE(PNP_WHY_TUNNEL, RDY_TAG_TUNNEL),
    TAG_LINE(PNP_WHY_SNAP, SND_ROW_NOT_READ),
    TAG_LINE(PNP_WHY_NO_PORT, SND_ROW_NO_PROG),
    TAG_LINE(PNP_WHY_DSHOT, RDY_TAG_DSHOT),
    TAG_LINE(PNP_WHY_ARMED, RDY_TAG_BENCH_ARMED),
    TAG_LINE(PNP_WHY_NODE_ARMED, RDY_TAG_NODE_ARMED),
    TAG_LINE(PNP_WHY_BEC, RDY_TAG_BEC),
    TAG_LINE(PNP_WHY_STOPPED, RDY_TAG_STOP),
    TAG_LINE(PNP_WHY_OFF_LATE, RDY_TAG_OFF_LATE),
    TAG_LINE(PNP_WHY_OTHER, RDY_TAG_OTHER_PROG),
    TAG_LINE(PNP_WHY_CLASSIC, RDY_TAG_D_SERIES),
    TAG_LINE(PREF_NO_NODE, RDY_TAG_NODE_UNLINKED),
    TAG_LINE(PREF_NOT_BOARD, RDY_TAG_BOARD_4),
    TAG_LINE(PREF_NOT_HERE, RDY_TAG_LOCAL),
    TAG_LINE(SND_NO_STREAM, SND_ROW_NO_STREAM),
    TAG_LINE(SND_NOT_READ, SND_ROW_NOT_READ),
    TAG_LINE(SND_NO_SLOT, SND_ROW_NO_SLOT),
    TAG_LINE(SND_THROTTLE, SND_ROW_THROTTLE),
    TAG_LINE(SND_SOURCE, SND_ROW_SOURCE),
    TAG_LINE(SND_RAIL_OFF, RDY_TAG_NODE_RAIL_OFF),
    TAG_LINE(SND_PORT_OFF, RDY_TAG_NODE_PORT_OFF),
    TAG_LINE(SND_PROG, SND_ROW_PROG),
    TAG_LINE(SND_NO_PROG, SND_ROW_NO_PROG),
    TAG_LINE(SND_SLOT, SND_ROW_SLOT),
    TAG_LINE(SND_PROG_NONE, SND_ROW_PROG_NONE),
    TAG_LINE(SNR_RAIL_5V, RDY_TAG_RAIL_5V),
    TAG_LINE(SNR_CHAN_SLEW, RDY_TAG_SLEW),
    TAG_LINE(RXP_SERVO_UNCONFIRMED, RDY_TAG_RX_UNREAD),
    TAG_LINE(RXP_SERVO_FED, RDY_TAG_RX_FED),
    TAG_LINE(SNT_WHY_RUNNING, RDY_TAG_TEST_RUNS),
    TAG_LINE(SNT_WHY_NO_NODE, RDY_TAG_NODE_UNLINKED),
    TAG_LINE(SNT_WHY_NO_STREAM, SND_ROW_NO_STREAM),
    TAG_LINE(SNT_WHY_STOPPED, RDY_TAG_STOP),
    TAG_LINE(SNT_WHY_NOT_SAFE, RDY_TAG_NODE_ARMED),
    TAG_LINE(SNT_WHY_NO_CHANS, RDY_TAG_NO_CHAN),
    TAG_LINE(SNT_WHY_NO_SLOT, SND_ROW_NO_SLOT),
    TAG_LINE(SNT_WHY_BEC, RDY_TAG_BEC),
    TAG_LINE(SNT_WHY_NO_STEPS, RDY_TAG_NO_STEPS),
    TAG_LINE(SNT_WHY_NO_SET, RDY_TAG_NO_SET),
    TAG_LINE(SNT_WHY_LOG, SVN_LOG_RUNNING),
    TAG_LINE(SNODE_LOCK_OFF_LATE, RDY_TAG_OFF_LATE),
    /* The formatted ones: PULSE MIN and MAX short of a Hitec model's
     * travel, pulses up to 6553us (65535 tenths); the carrier's input
     * under PROG5V_INPUT_MIN_MV. */
    { RDY_TXT_FMT, TX_SV_LIM_HITEC_RANGE, TX_RDY_TAG_HITEC_RANGE,
      { 6553u, 6553u }, lim_hitec_nums, hitec_tag },
    { RDY_TXT_FMT, TX_RA_RATE, TX_RDY_TAG_RATE, { 9999u, 0u },
      rauto_rate_nums, rate_tag },
    { RDY_TXT_FMT, TX_P5_IN_WHY, TX_P5_IN_TAG,
      { PROG5V_INPUT_MIN_MV / 1000u, 9u }, p5_in_nums, p5_in_tag },
};

const rdy_tag_t *ready_tags(size_t *n)
{
    *n = sizeof(k_tags) / sizeof(k_tags[0]);
    return k_tags;
}

/**
 * @brief Whether @p line is @p fmt filled in, to its end: any text for a
 *        `%s`, digits for a `%u`.
 * @param fmt  a UI_TEXT format of %s, %u and %%
 * @param line the text
 * @return true when @p line is @p fmt filled in, to its end
 */
static bool line_of(const char *fmt, const char *line)
{
    while (*fmt != '\0' && (*fmt != '%' || fmt[1] == '%')) {
        fmt += (*fmt == '%') ? 1 : 0;
        if (*fmt++ != *line++) {
            return false;
        }
    }
    if (*fmt == '\0') {
        return *line == '\0';
    }
    /* Past the field: one character or more, digits alone for `%u`. */
    while (*line != '\0' && (fmt[1] != 'u' || (*line >= '0' && *line <= '9'))) {
        if (line_of(fmt + 2, ++line)) {
            return true;
        }
    }
    return false;
}

const char *ready_tag(const char *why, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    why = (why != NULL) ? why : "";     /* no tag has an empty text */
    for (size_t i = 0; i < sizeof(k_tags) / sizeof(k_tags[0]); ++i) {
        const rdy_tag_t *t = &k_tags[i];
        if (t->src == (uint8_t)RDY_TXT_FMT) {
            unsigned v[2] = { 0u, 0u };
            if (t->nums(why, v)) {
                t->fmt(buf, n, v);
                return buf;
            }
            continue;
        }
        const char *full = (t->src == (uint8_t)RDY_TXT_SERVO)
                               ? ui_servo_str((servo_str_t)t->full)
                               : ui_tr((ui_text_id_t)t->full);
        if (t->src == (uint8_t)RDY_TXT_LINE ? line_of(full, why)
                                            : why == full) {
            if (t->tag == TX_RDY_TAG_RX_FED) {
                /* The output the receiver drives opens the line. */
                char out[8];
                snprintf(out, sizeof(out), "%.*s",
                         (int)strcspn(why, " "), why);
                snprintf(buf, n, TR(RDY_TAG_RX_FED), out);
                return buf;
            }
            snprintf(buf, n, "%s", ui_tr(t->tag));
            return buf;
        }
    }
    snprintf(buf, n, "%s", why);
    return buf;
}

void ready_set_why(rdy_row_t *r, const char *why)
{
    r->why = why;
    (void)ready_tag(why, r->value, sizeof(r->value));
}

void ready_say_on(rdy_row_t *r, const char *word, const char *what)
{
    char v[sizeof(r->value)];
    r->on = true;
    if (r->st != (uint8_t)RDY_BAD) {
        r->st = (uint8_t)RDY_LIVE;
        const bool more = what != NULL && what[0] != '\0';
        snprintf(v, sizeof(v), "%s%s%s", word, more ? " " : "",
                 more ? what : "");
        memcpy(r->value, v, sizeof(v));
        return;
    }
    /* Red: the reasons whose tag has no room behind the word. */
    const struct {
        const char *tag, *on;
    } k_short[] = {
        { TR(RDY_TAG_SUPPLY_CAPS), TR(RDY_ON_CAPS) },
        { TR(RDY_TAG_NEEDS_PD), TR(RDY_ON_NEEDS_PD) },
        { TR(RDY_TAG_PD_5V), TR(RDY_ON_PD_5V) },
    };
    unsigned in[2];
    if (p5_in_nums(r->why, in)) {
        snprintf(r->value, sizeof(r->value), TR(RDY_ON_INPUT),
                 prog5v_box_input_need_v());
        return;
    }
    for (size_t i = 0; i < sizeof(k_short) / sizeof(k_short[0]); ++i) {
        if (strcmp(r->value, k_short[i].tag) == 0) {
            snprintf(r->value, sizeof(r->value), "%s", k_short[i].on);
            return;
        }
    }
    const int cells = snprintf(v, sizeof(v), "%s: %.48s", word, r->value);
    if (gfx_text_width(SV_FONT_LABEL, v, 1)
            > READY_VALUE_CELLS * SV_CELL || cells >= (int)sizeof(v)) {
        snprintf(v, sizeof(v), "%s", word);     /* a tap names the reason */
    }
    memcpy(r->value, v, sizeof(v));
}
