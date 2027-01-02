/**
 * @file
 * @brief The limit run's outbox and report, and the words the screen and the
 *        report name a verdict, a reason and a phase by: see servo_limrun.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_limrun.h"

#include <stdio.h>
#include <string.h>

#include "servo_limrun_int.h"

/* ------------------------------------------------------------ the outbox */

/**
 * @brief Whether an ended run writes no file: CENTER, FINE CENTER, and a LOAD
 *        RUN that measured nothing.
 * @param r Run state.
 * @return true when it writes none
 */
static bool no_files(const servo_limrun_t *r)
{
    return r->cfg.center_only || r->cfg.fine
           || (r->cfg.load != 0u && r->load.rows_n == 0u);
}

servo_test_out_t servo_limrun_peek(servo_limrun_t *r, const char **text)
{
    if (text != NULL) {
        *text = "";
    }
    if (r == NULL || r->state != SERVO_LIMRUN_DONE || r->out_done
        || no_files(r)) {
        return SERVO_TEST_OUT_NONE;
    }
    const bool rows = r->cfg.load != 0u || r->rows_n > 0u;
    if (!r->out_open) {
        return rows ? SERVO_TEST_OUT_OPEN : SERVO_TEST_OUT_OPEN_TXT;
    }
    /* LIMITnnn.CSV first, then the report: the order the logger writes an
     * automatic test's two files in, one open at a time. */
    if (!r->out_csv) {
        if (rows
            && servo_limrun_csv_line(r, r->out_line, r->scratch,
                                     sizeof(r->scratch))) {
            if (text != NULL) {
                *text = r->scratch;
            }
            return SERVO_TEST_OUT_CSV;
        }
        r->out_csv  = true;
        r->out_line = 0u;
        r->out_end  = r->cfg.load != 0u;     /* a LOAD RUN has no report */
    }
    if (!r->out_end) {
        if (servo_limrun_report_line(r, r->out_line, r->scratch,
                                     sizeof(r->scratch))) {
            if (text != NULL) {
                *text = r->scratch;
            }
            return SERVO_TEST_OUT_TXT;
        }
        r->out_end = true;
    }
    return SERVO_TEST_OUT_END;
}

void servo_limrun_pop(servo_limrun_t *r)
{
    if (r == NULL || r->state != SERVO_LIMRUN_DONE || r->out_done) {
        return;
    }
    if (!r->out_open) {
        r->out_open = true;
    } else if (!r->out_end) {
        ++r->out_line;
    } else {
        r->out_done = true;
    }
}

bool servo_limrun_drained(const servo_limrun_t *r)
{
    return r == NULL || r->state == SERVO_LIMRUN_IDLE
        || (r->state == SERVO_LIMRUN_DONE
            && (r->out_done || no_files(r)));
}

/* ------------------------------------------------------------ the report */

/**
 * @brief One line at a time, found by counting, as the automatic test's report
 *        is (servo_report.c): a cursor walks the lines in order and prints the
 *        one asked for.
 */
typedef struct {
    unsigned want,                          /**< index asked for                        */
             at;                            /**< index of the next line                 */
    char    *buf;           /**< out: the line                          */
    size_t   n;             /**< size of buf, bytes                     */
    const char *const *text;    /**< the language table; NULL for English */
} cur_t;

/** @brief The text of string id in the language of c. */
#define LS(id) servo_str_in(c->text, SERVO_STR_##id)

/**
 * @brief The run's angle source by name.
 * @param g The run's settings.
 * @return g->source, or "AS5600" while it is empty.
 */
static const char *src_name(const servo_limrun_cfg_t *g)
{
    return (g->source[0] != '\0') ? g->source : "AS5600";
}

/**
 * @brief Count one line, and tell whether it is the one asked for.
 *
 * @param c Cursor. Its count goes up whether or not this is the line.
 * @return true when the line counted is the one asked for.
 */
static bool here(cur_t *c)
{
    return c->want == c->at++;
}

/**
 * @brief Write an empty line when it is the one asked for.
 *
 * @param c Cursor; buf is set to "" when this is the line asked for.
 * @return true when the line asked for is this one.
 */
static bool blank(cur_t *c)
{
    if (here(c)) {
        c->buf[0] = '\0';
        return true;
    }
    return false;
}

/**
 * @brief Write a table entry when it is the line asked for.
 *
 * @param c  Cursor; buf holds the entry when this is the line asked for.
 * @param id Table entry to write, in the cursor's language.
 * @return true when the line asked for is this one.
 */
static bool text_line(cur_t *c, servo_str_t id)
{
    if (here(c)) {
        snprintf(c->buf, c->n, "%s", servo_str_in(c->text, id));
        return true;
    }
    return false;
}

/**
 * @brief The lines of one end of the search: its result, and with the
 *        encoder on, its angle.
 *
 * A side not run gives the not-run line; a bound end gives the bind and the
 * limit pulses with the baseline and knee currents; a free end gives its
 * limit pulse and the baseline current.  The angle line follows a run end
 * when cfg.enc_on is set.
 *
 * @param r    Run state; its cfg gives enc_on.
 * @param c    Cursor.
 * @param e    The end's result.
 * @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI; picks the label.
 * @return true when the line asked for is one of this end's lines.
 */
static bool end_lines(const servo_limrun_t *r, cur_t *c,
                      const servo_limrun_side_t *e, uint8_t side)
{
    const char *label = side == SERVO_LIMRUN_LO ? LS(L_R_LOW) : LS(L_R_HIGH);
    if (here(c)) {
        if (!e->done) {
            snprintf(c->buf, c->n, LS(L_R_END_NOT_RUN), label);
        } else if (e->bound) {
            snprintf(c->buf, c->n, LS(L_R_END_BOUND), label,
                     (unsigned)e->bind_us, (unsigned)e->limit_us,
                     (double)e->baseline_a, (double)e->knee_a);
        } else {
            snprintf(c->buf, c->n, LS(L_R_END_FREE), label,
                     (unsigned)e->limit_us, (double)e->baseline_a);
        }
        return true;
    }
    if (e->done && e->bound && e->limit_us == r->ctr_us
        && text_line(c, SERVO_STR_L_R_CENTER)) {
        return true;
    }
    if (r->cfg.enc_on && e->done && here(c)) {
        if (e->enc) {
            snprintf(c->buf, c->n, LS(L_R_ANGLE), src_name(&r->cfg),
                     (double)e->enc_deg);
        } else {
            snprintf(c->buf, c->n, LS(L_R_ANGLE_NONE), src_name(&r->cfg));
        }
        return true;
    }
    return false;
}

/**
 * @brief After a run that programs and ended early: what LEFT and RIGHT hold
 *        against before; the pulses changed; and RESTORE before a new run
 *        where there is something to restore.
 *
 * @param r Run state.
 * @param c Cursor.
 * @return true when the line asked for is one of these.
 */
static bool held_lines(const servo_limrun_t *r, cur_t *c)
{
    uint16_t was[2], now[2];
    if (!servo_limrun_last(r, was, now)) {
        return false;
    }
    const uint8_t ccw = r->cfg.family != SERVO_LIMRUN_FAM_KST
                                && r->servo.reversion
                            ? SERVO_LIMRUN_REG_CCW : 0u;
    if (here(c)) {
        snprintf(c->buf, c->n, LS(L_R_HELD),
                 servo_limrun_reg_name(r->cfg.family,
                                       (uint8_t)(SERVO_LIMRUN_LEFT | ccw)),
                 (unsigned)was[0], (unsigned)now[0],
                 servo_limrun_reg_name(r->cfg.family,
                                       (uint8_t)(SERVO_LIMRUN_RIGHT | ccw)),
                 (unsigned)was[1], (unsigned)now[1]);
        return true;
    }
    if (r->pulses_landed && here(c)) {
        const uint16_t *p0 = r->servo.pulse_dus, *p = r->pulse_now;
        snprintf(c->buf, c->n, LS(L_R_HELD_PULSES),
                 (unsigned)(p0[SERVO_LIMRUN_P_LOWER] / 10u),
                 (unsigned)(p[SERVO_LIMRUN_P_LOWER] / 10u),
                 (unsigned)(p0[SERVO_LIMRUN_P_UPPER] / 10u),
                 (unsigned)(p[SERVO_LIMRUN_P_UPPER] / 10u));
        return true;
    }
    return servo_limrun_held(r, was)
           && text_line(c, SERVO_STR_L_R_HELD_RESTORE);
}

/**
 * @brief Each end judged for its place: its pulse, its share of the travel,
 *        whether it was asked about and what became of it; then what to check
 *        where one was asked about.
 *
 * @param r Run state.
 * @param c Cursor.
 * @return true when the line asked for is one of these.
 */
static bool near_lines(const servo_limrun_t *r, cur_t *c)
{
    bool asked = false;
    for (uint8_t s = 0; s < 2u; ++s) {
        const servo_limrun_end_t *e = &r->end[s];
        asked = asked || e->asked != (uint8_t)SERVO_LIMRUN_END_NOT_ASKED;
        if (e->judged && here(c)) {
            snprintf(c->buf, c->n, LS(L_R_NEAR),
                     s == SERVO_LIMRUN_LO ? LS(L_R_LOW) : LS(L_R_HIGH),
                     (unsigned)e->us, (unsigned)e->pct, (unsigned)e->value,
                     (unsigned)e->of,
                     servo_str_in(c->text, servo_limrun_end_str(r, s)));
            return true;
        }
    }
    return asked && text_line(c, SERVO_STR_L_R_NEAR_CHECK);
}

/**
 * @brief The head of the report: title, result, device and settings, the
 *        search, the meter, the limits, the duration and the two ends.
 *
 * @param r Run state.
 * @param c Cursor.
 * @return true when the line asked for is in the head.
 */
static bool head_lines(const servo_limrun_t *r, cur_t *c)
{
    const servo_limrun_cfg_t *g = &r->cfg;
    if (text_line(c, SERVO_STR_L_R_TITLE)) {
        return true;
    }
    if (here(c)) {
        const char *v = servo_str_in(c->text,
                                     servo_limrun_verdict_str(r->verdict));
        if (r->why != SERVO_LIMRUN_WHY_NONE && !r->return_cut) {
            snprintf(c->buf, c->n, LS(R_RESULT_WHY), v,
                     servo_str_in(c->text, servo_limrun_why_str(r)));
        } else {
            snprintf(c->buf, c->n, LS(R_RESULT), v);
        }
        return true;
    }
    if (held_lines(r, c)) {
        return true;
    }
    if (r->return_cut && here(c)) {
        snprintf(c->buf, c->n, LS(L_R_CUT),
                 servo_str_in(c->text, servo_limrun_why_str(r)));
        return true;
    }
    if (here(c)) {
        snprintf(c->buf, c->n, LS(R_DEVICE), g->dut);
        return true;
    }
    if (g->servo_id[0] != '\0' && here(c)) {
        snprintf(c->buf, c->n, LS(R_SERVO_ID), g->servo_id);
        return true;
    }
    if (here(c)) {
        snprintf(c->buf, c->n, LS(R_FIRMWARE), g->firmware);
        return true;
    }
    /* The mode asked for, said as asked while no search ran: a run that
     * ended before its first search did not search or program.  The pulses
     * are set before the first search, so a pulse write that landed is
     * said as done whether or not a search followed. */
    const bool ran = r->searched;
    const bool pulsed = g->set_pulses && r->pulses_landed;
    const bool kst = g->family == SERVO_LIMRUN_FAM_KST;
    const servo_str_t mode =
        g->program && !kst ? (ran ? SERVO_STR_L_R_MODE_PROGRAM_HITEC
                                  : SERVO_STR_L_R_MODE_PROGRAM_NONE_HITEC)
        : g->program    ? (ran ? SERVO_STR_L_R_MODE_PROGRAM
                               : SERVO_STR_L_R_MODE_PROGRAM_NONE)
        : g->set_pulses ? (ran      ? SERVO_STR_L_R_MODE_PULSES
                           : pulsed ? SERVO_STR_L_R_MODE_PULSES_SET_NONE
                                    : SERVO_STR_L_R_MODE_PULSES_NONE)
                        : (ran ? SERVO_STR_L_R_MODE_SEARCH
                               : SERVO_STR_L_R_MODE_SEARCH_NONE);
    if (text_line(c, mode)) {
        return true;
    }
    if (here(c)) {
        snprintf(c->buf, c->n, LS(L_R_OUTPUT), g->output,
                 (unsigned)g->frame_hz);
        return true;
    }
    if (here(c)) {
        snprintf(c->buf, c->n, LS(L_R_PULSE), (unsigned)g->center_us,
                 (unsigned)g->min_us, (unsigned)g->max_us);
        return true;
    }
    if (r->searched && here(c)) {
        /* Where the searches ran: the servo's own pulses once read.  A run
         * that ended before its first search has no such line. */
        snprintf(c->buf, c->n, LS(L_R_SEARCH), (unsigned)r->ctr_us,
                 (unsigned)r->end_us[SERVO_LIMRUN_LO],
                 (unsigned)r->end_us[SERVO_LIMRUN_HI]);
        return true;
    }
    if (here(c)) {
        snprintf(c->buf, c->n, LS(L_R_METER),
                 (g->meter[0] != '\0') ? g->meter : "INA3221",
                 (double)g->shunt_dmohm / 10.0);
        return true;
    }
    if (here(c)) {
        servo_limit_cfg_t d;
        servo_limit_defaults(&d, g->center_us, true);
        snprintf(c->buf, c->n, LS(L_R_RULE), (double)d.knee_ratio,
                 (double)d.knee_margin_a);
        return true;
    }
    if (here(c)) {
        snprintf(c->buf, c->n, LS(L_R_PROTECT),
                 (double)SERVO_LIMRUN_HARD_MA / 1000.0,
                 (double)SERVO_LIMRUN_STALL_MA / 1000.0,
                 (unsigned)SERVO_LIMRUN_STALL_MS,
                 (unsigned)SERVO_LIMRUN_STALE_OF(g),
                 (unsigned)(SERVO_LIMRUN_SEARCH_MS / 1000u));
        return true;
    }
    if (here(c)) {
        const uint32_t ms = r->end_ms - r->start_ms;
        snprintf(c->buf, c->n, LS(R_DURATION), (unsigned long)(ms / 1000u),
                 (unsigned long)((ms % 1000u) / 100u));
        return true;
    }
    /* The AS5600 off, or a source that did not answer at the start. */
    const bool imu = strcmp(src_name(g), "AS5600") != 0;
    const bool silent = !g->enc_on && (imu || g->enc_silent);
    if (!g->enc_on && !silent && text_line(c, SERVO_STR_L_R_ENC_OFF)) {
        return true;
    }
    if (silent && here(c)) {
        snprintf(c->buf, c->n, LS(L_R_SRC_OFF), src_name(g));
        return true;
    }
    if (g->enc_on && here(c)) {
        snprintf(c->buf, c->n, LS(R_SOURCE), src_name(g));
        return true;
    }
    if (g->enc_on && imu && r->enc_gap.count > 0u && here(c)) {
        snprintf(c->buf, c->n,
                 g->enc_node ? LS(R_NODE_GAPS) : LS(R_IMU_GAPS),
                 (unsigned long)r->enc_gap.count,
                 (unsigned long)r->enc_gap.longest_ms,
                 (unsigned)SERVO_GAP_MAX_MS,
                 (unsigned)(SERVO_GAP_EVERY_MS / 1000u));
        return true;
    }
    if (g->enc_on && !imu && r->enc_gap.count > 0u && here(c)) {
        snprintf(c->buf, c->n, LS(R_ENC_GAPS),
                 (unsigned long)r->enc_gap.count,
                 (unsigned long)r->enc_gap.longest_ms,
                 (unsigned)SERVO_GAP_MAX_MS,
                 (unsigned)(SERVO_GAP_EVERY_MS / 1000u));
        return true;
    }
    if (blank(c) || text_line(c, SERVO_STR_L_R_ENDS_HEAD)) {
        return true;
    }
    return end_lines(r, c, &r->first[SERVO_LIMRUN_LO], SERVO_LIMRUN_LO)
        || end_lines(r, c, &r->first[SERVO_LIMRUN_HI], SERVO_LIMRUN_HI)
        || near_lines(r, c);
}

/**
 * @brief Name table entry for the side a register's value was found on.
 *
 * @param r Run state.
 * @param g Register, SERVO_LIMRUN_LEFT or SERVO_LIMRUN_RIGHT.
 * @return SIDE_LO or SIDE_HI for the side found, SIDE_UNKNOWN for none.
 */
static servo_str_t side_word(const servo_limrun_t *r, int g)
{
    switch (r->reg_side[g]) {
    case SERVO_LIMRUN_LO: return SERVO_STR_L_R_SIDE_LO;
    case SERVO_LIMRUN_HI: return SERVO_STR_L_R_SIDE_HI;
    default:              return SERVO_STR_L_R_SIDE_UNKNOWN;
    }
}

/**
 * @brief A share of travel, 0.1us over 0.1us, as three decimals; "-" for
 *        none.
 *
 * @param buf  Out: the text.
 * @param n    Size of buf, bytes.
 * @param d    Travel, 0.1us.
 * @param span Full span, 0.1us; 0 or less gives "-".
 */
static void share_text(char *buf, size_t n, int32_t d, int32_t span)
{
    if (d <= 0 || span <= 0) {
        snprintf(buf, n, "-");
    } else {
        snprintf(buf, n, "%.3f", (double)d / (double)span);
    }
}

/**
 * @brief A register count as text: "-" for none, else the count.
 *
 * @param buf Out: the text.
 * @param n   Size of buf, bytes.
 * @param v   Count; 0 for none.
 */
static void raw_text(char *buf, size_t n, uint16_t v)
{
    if (v == 0u) {
        snprintf(buf, n, "-");
    } else {
        snprintf(buf, n, "%u", (unsigned)v);
    }
}

/**
 * @brief A register's label as the report's column has it: KST's own words,
 *        a Hitec register by servo_limrun_reg_name() padded to that column.
 *
 * @param r   Run state.
 * @param c   Cursor: the language.
 * @param g   Register, SERVO_LIMRUN_LEFT or SERVO_LIMRUN_RIGHT.
 * @param buf Out: the label, a space after it.
 * @param n   Size of buf, bytes.
 */
static void reg_label(const servo_limrun_t *r, const cur_t *c, int g,
                      char *buf, size_t n)
{
    const char *col = g == SERVO_LIMRUN_LEFT ? LS(L_R_LEFT) : LS(L_R_RIGHT);
    if (r->cfg.family == SERVO_LIMRUN_FAM_KST) {
        snprintf(buf, n, "%s", col);
        return;
    }
    /* r->servo.reversion holds a Hitec servo's CCW. */
    const uint8_t reg = (uint8_t)((unsigned)g
                                  | (r->servo.reversion ? SERVO_LIMRUN_REG_CCW
                                                        : 0u));
    char head[28];
    snprintf(head, sizeof(head), "%s:",
             servo_limrun_reg_name(r->cfg.family, reg));
    const int w = (int)strlen(col) - 1;
    snprintf(buf, n, "%-*s ", w > 0 ? w : 0, head);
}

/**
 * @brief The lines of one register: its angle, count and side, then its linear
 *        fit once the side is found and needed.
 *
 * @param r Run state.
 * @param c Cursor.
 * @param g Register, SERVO_LIMRUN_LEFT or SERVO_LIMRUN_RIGHT.
 * @return true when the line asked for is one of this register's lines.
 */
static bool reg_lines(const servo_limrun_t *r, cur_t *c, int g)
{
    if (here(c)) {
        char name[32];
        reg_label(r, c, g, name, sizeof(name));
        snprintf(c->buf, c->n, LS(L_R_REG), name,
                 (unsigned)r->servo.angle[g], (unsigned)r->cur[g],
                 servo_str_in(c->text, side_word(r, g)));
        return true;
    }
    const int8_t s = r->reg_side[g];
    if (s >= 0 && r->need[s] && here(c)) {
        const int32_t span = span_now(r, (uint8_t)s);
        char f0[12], fb[12], v1[8], f1[12], v2[8];
        share_text(f0, sizeof(f0), r->d0_dus[s], span);
        share_text(fb, sizeof(fb), r->db_dus[s], span);
        raw_text(v1, sizeof(v1), r->v1[s]);
        share_text(f1, sizeof(f1), r->d1_dus[s], span);
        raw_text(v2, sizeof(v2),
                 (r->stage[s] == ST_FINAL || r->stage[s] == ST_DONE)
                     ? r->v2[s] : 0u);
        snprintf(c->buf, c->n, LS(L_R_REG_LIN), f0, fb, v1, f1, v2);
        return true;
    }
    return false;
}

/**
 * @brief NEUTRAL, PULSE LOWER and PULSE UPPER, 0.1us, as microseconds.
 *
 * @param dus Pulse width, 0.1us.
 * @return pulse width, us.
 */
static double us_of(uint16_t dus)
{
    return (double)dus / 10.0;
}

/**
 * @brief The programming section: the servo, its pulses, what was written,
 *        the backup and restore lines, and the check ends.
 *
 * @param r Run state.
 * @param c Cursor.
 * @return true when the line asked for is in the section.
 */
static bool prog_lines(const servo_limrun_t *r, cur_t *c)
{
    const bool hitec = r->cfg.family != SERVO_LIMRUN_FAM_KST;
    if (blank(c) || text_line(c, hitec ? SERVO_STR_L_R_PROG_HEAD_HITEC
                                       : SERVO_STR_L_R_PROG_HEAD)) {
        return true;
    }
    if (!r->cfg.read) {
        return text_line(c, SERVO_STR_L_R_PROG_OFF);
    }
    if (!r->read_once) {
        return text_line(c, r->unread ? SERVO_STR_L_R_NOT_READ
                                      : SERVO_STR_L_R_PROG_NO_SERVO);
    }
    if (here(c)) {
        if (hitec) {
            snprintf(c->buf, c->n, LS(L_R_SERVO_HITEC),
                     r->cfg.family == SERVO_LIMRUN_FAM_HITEC_D ? "D SERIES"
                                                               : "CLASSIC",
                     r->servo.reversion ? "CCW" : "CW");
        } else {
            snprintf(c->buf, c->n, LS(L_R_SERVO), r->servo.type,
                     r->servo.reversion ? LS(R_ON) : LS(R_OFF));
        }
        return true;
    }
    const uint16_t *p0 = r->servo.pulse_dus;
    if (here(c)) {
        snprintf(c->buf, c->n, hitec ? LS(L_R_PULSES_HITEC) : LS(L_R_PULSES),
                 us_of(p0[SERVO_LIMRUN_P_NEUTRAL]),
                 us_of(p0[SERVO_LIMRUN_P_LOWER]),
                 us_of(p0[SERVO_LIMRUN_P_UPPER]));
        return true;
    }
    if (r->cfg.set_pulses && here(c)) {
        snprintf(c->buf, c->n, LS(L_R_PULSE_SET),
                 us_of(p0[SERVO_LIMRUN_P_LOWER]),
                 us_of(r->pulse_now[SERVO_LIMRUN_P_LOWER]),
                 us_of(p0[SERVO_LIMRUN_P_UPPER]),
                 us_of(r->pulse_now[SERVO_LIMRUN_P_UPPER]));
        return true;
    }
    if (r->why == SERVO_LIMRUN_WHY_RANGE && here(c)) {
        snprintf(c->buf, c->n, LS(L_R_RANGE),
                 us_of(r->pulse_now[SERVO_LIMRUN_P_LOWER]),
                 us_of(r->pulse_now[SERVO_LIMRUN_P_UPPER]),
                 (unsigned)r->cfg.min_us, (unsigned)r->cfg.max_us);
        return true;
    }
    if (!r->cfg.program) {
        if (text_line(c, SERVO_STR_L_R_PROG_OFF)) {
            return true;
        }
    } else if (r->verdict == SERVO_LIMRUN_FREE) {
        if (text_line(c, SERVO_STR_L_R_PROG_FREE)) {
            return true;
        }
    } else {
        if (reg_lines(r, c, SERVO_LIMRUN_LEFT)
            || reg_lines(r, c, SERVO_LIMRUN_RIGHT)) {
            return true;
        }
        if (here(c)) {
            snprintf(c->buf, c->n, LS(L_R_METHOD),
                     (unsigned)SERVO_LIMRUN_OVERSET_PCT);
            return true;
        }
    }
    if (here(c)) {
        snprintf(c->buf, c->n, LS(L_R_WRITES), r->writes, r->write_ops,
                 (unsigned)SERVO_LIMRUN_WRITES_MAX, r->sessions);
        return true;
    }
    /* The programmer holds the values before the run from the run's first
     * write on: a run that sent none has no backup.  A write cut off on its
     * way counts: it may have landed. */
    if ((r->write_ops > 0u || limrun_restore(r)) && here(c)) {
        if (r->servo.backup[0] != '\0') {
            snprintf(c->buf, c->n, LS(L_R_BACKUP), r->servo.backup);
        } else if (r->servo.record[0] != '\0') {
            snprintf(c->buf, c->n, LS(L_R_BACKUP_KEPT), r->servo.record);
        } else {
            snprintf(c->buf, c->n, "%s", LS(L_R_BACKUP_MEM));
        }
        return true;
    }
    if (limrun_restore(r)
        && text_line(c, SERVO_STR_L_R_RESTORE)) {
        return true;
    }
    if (!r->cfg.program || r->verdict == SERVO_LIMRUN_FREE) {
        return false;
    }
    if (blank(c) || text_line(c, SERVO_STR_L_R_CHECK_HEAD)) {
        return true;
    }
    return end_lines(r, c, &r->after[SERVO_LIMRUN_LO], SERVO_LIMRUN_LO)
        || end_lines(r, c, &r->after[SERVO_LIMRUN_HI], SERVO_LIMRUN_HI);
}

/**
 * @brief The last lines of the report: the unit note when programming, the
 *        positions LIMITnnn.CSV holds and any past its cap, and the bench
 *        line.
 *
 * @param r Run state.
 * @param c Cursor.
 * @return true when the line asked for is one of these.
 */
static bool tail_lines(const servo_limrun_t *r, cur_t *c)
{
    if (blank(c)) {
        return true;
    }
    const servo_str_t unit =
        r->cfg.family == SERVO_LIMRUN_FAM_HITEC_D   ? SERVO_STR_L_R_UNIT_HITEC_D
        : r->cfg.family == SERVO_LIMRUN_FAM_HITEC_C ? SERVO_STR_L_R_UNIT_HITEC_C
                                                    : SERVO_STR_L_R_UNIT;
    if (r->cfg.program && text_line(c, unit)) {
        return true;
    }
    if (r->rows_n > 0u && here(c)) {
        if (r->rows_past > 0u) {
            snprintf(c->buf, c->n, LS(L_R_ROWS_PAST),
                     (unsigned long)r->rows_n + r->rows_past,
                     (unsigned)r->rows_n, (unsigned long)r->rows_past);
        } else {
            snprintf(c->buf, c->n, LS(L_R_ROWS), (unsigned)r->rows_n);
        }
        return true;
    }
    return text_line(c, SERVO_STR_L_R_BENCH);
}

bool servo_limrun_report_line(const servo_limrun_t *r, unsigned idx,
                              char *buf, size_t n)
{
    if (r == NULL || buf == NULL || n == 0u
        || r->state != SERVO_LIMRUN_DONE) {
        return false;
    }
    cur_t c = { idx, 0u, buf, n, r->cfg.text };
    return head_lines(r, &c) || prog_lines(r, &c) || tail_lines(r, &c);
}

/* -------------------------------------------------------------- the words */

servo_str_t servo_limrun_verdict_str(servo_limrun_verdict_t v)
{
    switch (v) {
    case SERVO_LIMRUN_FOUND:   return SERVO_STR_L_FOUND;
    case SERVO_LIMRUN_FREE:    return SERVO_STR_L_FREE;
    case SERVO_LIMRUN_PASS:    return SERVO_STR_PASS;
    case SERVO_LIMRUN_FAIL:    return SERVO_STR_FAIL;
    default:                   return SERVO_STR_ABORTED;
    }
}

bool servo_limrun_why_error(servo_limrun_why_t why,
                            servo_test_abort_t test_why)
{
    switch (why) {
    case SERVO_LIMRUN_WHY_TEST:       return servo_test_abort_error(test_why);
    case SERVO_LIMRUN_WHY_HARD:
    case SERVO_LIMRUN_WHY_CLIPPED:
    case SERVO_LIMRUN_WHY_STALL:
    case SERVO_LIMRUN_WHY_NO_VOLTAGE: return true;
    default:                          return false;
    }
}

servo_str_t servo_limrun_why_str(const servo_limrun_t *r)
{
    if (r == NULL) {
        return SERVO_STR_AB_NONE;
    }
    if (r->error != SERVO_TEST_AB_NONE) {
        return servo_test_abort_str(r->error);
    }
    switch (r->why) {
    case SERVO_LIMRUN_WHY_TEST:           return servo_test_abort_str(r->test_why);
    case SERVO_LIMRUN_WHY_HARD:           return SERVO_STR_L_WHY_HARD;
    case SERVO_LIMRUN_WHY_CLIPPED:        return SERVO_STR_L_WHY_CLIPPED;
    case SERVO_LIMRUN_WHY_STALL:          return SERVO_STR_L_WHY_STALL;
    case SERVO_LIMRUN_WHY_SEARCH_LONG:    return SERVO_STR_L_WHY_SEARCH_LONG;
    case SERVO_LIMRUN_WHY_SUPPLY_CHANGED: return SERVO_STR_L_WHY_SUPPLY;
    case SERVO_LIMRUN_WHY_BENCH:          return SERVO_STR_L_WHY_BENCH;
    case SERVO_LIMRUN_WHY_NOT_KST:        return SERVO_STR_L_WHY_NOT_KST;
    case SERVO_LIMRUN_WHY_PROG:           return SERVO_STR_L_WHY_PROG;
    case SERVO_LIMRUN_WHY_WRITE:          return SERVO_STR_L_WHY_WRITE;
    case SERVO_LIMRUN_WHY_OTHER_VALUES:   return SERVO_STR_L_WHY_OTHER;
    case SERVO_LIMRUN_WHY_MAPPING:        return SERVO_STR_L_WHY_MAPPING;
    case SERVO_LIMRUN_WHY_SMALLEST:       return SERVO_STR_L_WHY_SMALLEST;
    case SERVO_LIMRUN_WHY_WRITE_CAP:      return SERVO_STR_L_WHY_CAP;
    case SERVO_LIMRUN_WHY_STILL_BINDS:    return SERVO_STR_L_WHY_STILL;
    case SERVO_LIMRUN_WHY_NO_VOLTAGE:     return SERVO_STR_L_WHY_NO_VOLTAGE;
    case SERVO_LIMRUN_WHY_NO_STOP:        return SERVO_STR_L_WHY_NO_STOP;
    case SERVO_LIMRUN_WHY_BEFORE_NEUTRAL: return SERVO_STR_L_WHY_BEFORE_NEUTRAL;
    case SERVO_LIMRUN_WHY_NEUTRAL:        return SERVO_STR_L_WHY_NEUTRAL;
    case SERVO_LIMRUN_WHY_RANGE:          return SERVO_STR_L_WHY_RANGE;
    case SERVO_LIMRUN_WHY_NOT_HITEC:      return SERVO_STR_L_WHY_NOT_HITEC;
    case SERVO_LIMRUN_WHY_NOT_STILL:      return SERVO_STR_RA_WHY_NOT_STILL;
    case SERVO_LIMRUN_WHY_NOT_AT_REST:    return SERVO_STR_L_WHY_NOT_AT_REST;
    case SERVO_LIMRUN_WHY_NOT_SEEN:       return SERVO_STR_L_WHY_NOT_SEEN;
    case SERVO_LIMRUN_WHY_LOADED:         return SERVO_STR_L_WHY_LOADED;
    case SERVO_LIMRUN_WHY_CENTER:         return SERVO_STR_L_WHY_CENTER;
    case SERVO_LIMRUN_WHY_NEAR:           return SERVO_STR_L_WHY_NEAR;
    case SERVO_LIMRUN_WHY_NEW_CENTER:     return SERVO_STR_RA_WHY_NEUTRAL;
    case SERVO_LIMRUN_WHY_NARROW:         return SERVO_STR_L_WHY_NARROW;
    default:                              return SERVO_STR_AB_NONE;
    }
}

servo_str_t servo_limrun_phase_str(servo_limrun_phase_t ph)
{
    switch (ph) {
    case SERVO_LIMRUN_PH_SEARCH:  return SERVO_STR_L_PH_SEARCH;
    case SERVO_LIMRUN_PH_SAFE:    return SERVO_STR_L_PH_SAFE;
    case SERVO_LIMRUN_PH_CONNECT: return SERVO_STR_L_PH_CONNECT;
    case SERVO_LIMRUN_PH_WRITE:   return SERVO_STR_L_PH_WRITE;
    case SERVO_LIMRUN_PH_LEAVE:   return SERVO_STR_L_PH_LEAVE;
    case SERVO_LIMRUN_PH_ARM:     return SERVO_STR_L_PH_ARM;
    case SERVO_LIMRUN_PH_PROBE:   return SERVO_STR_L_PH_PROBE;
    case SERVO_LIMRUN_PH_CHECK:   return SERVO_STR_L_PH_CHECK;
    case SERVO_LIMRUN_PH_RETURN:  return SERVO_STR_L_PH_RETURN;
    case SERVO_LIMRUN_PH_FIRST:   return SERVO_STR_PH_FIRST;
    case SERVO_LIMRUN_PH_ASK_MOVE:
    case SERVO_LIMRUN_PH_ASK_SERVO:
    case SERVO_LIMRUN_PH_ASK_END: return SERVO_STR_PH_ASK;
    case SERVO_LIMRUN_PH_CENTER:
    case SERVO_LIMRUN_PH_HOLD:    return SERVO_STR_PH_CENTER;
    case SERVO_LIMRUN_PH_SWEEP:   return SERVO_STR_L_PH_SWEEP;
    default:                      return SERVO_STR_PHASE_NONE;
    }
}
