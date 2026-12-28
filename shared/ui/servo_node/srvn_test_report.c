/**
 * @file
 * @brief SERVO NODE > TEST: the run's words, its NTESTnnn.CSV rows and
 *        its NTESTnnn.TXT report, and the hand-out of both to the card
 *        (srvn_test_run.h).
 *
 * The CSV: one row a window from the node's ARMED to the run's end, in
 * columns `time (s);step (V);phase;moving;rail (V);vin (V);window;gap (ms)`
 * and for each run channel `sK pulse (us);sK current (A);sK max (A);sK
 * voltage (V)`.  `gap (ms)` holds a late window gap's length on the first
 * row after it, else 0.  The rows wait in a ring of SNT_ROWS for the card;
 * a row that finds it full is not written and the report counts it.
 *
 * The report is made a line at a time as the card takes it, from the
 * run's figures: nothing of it is held.
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_test_run.h"
#include "srvn_test_run_test.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "settings.h"
#include "srvn_model.h"
/* ui_text.h last: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"

/* ---------------------------------------------------------------- words */

const char *snt_end_text(snt_end_t end)
{
    switch (end) {
    case SNT_END_DONE:    return TR(SNT_END_DONE);
    case SNT_END_USER:    return TR(SV_STOP_TEST);
    case SNT_END_STOP:    return TR(SNT_END_STOP);
    case SNT_END_LINK:    return TR(SNT_END_LINK);
    case SNT_END_STREAM:  return TR(SNT_END_STREAM);
    case SNT_END_LATE:    return TR(SNT_END_LATE);
    case SNT_END_LEFT:    return TR(SNT_END_LEFT);
    case SNT_END_SCREEN:  return TR(SNT_END_SCREEN);
    case SNT_END_TRIP:    return TR(SNT_END_TRIP);
    case SNT_END_STALL:   return TR(SNT_END_STALL);
    case SNT_END_STALL_P: return TR(SNT_END_STALL_P);
    case SNT_END_RAIL:    return TR(SNT_END_RAIL);
    case SNT_END_PREP:    return TR(SNT_END_PREP);
    case SNT_END_CARD:    return TR(SNT_END_CARD);
    case SNT_END_TOUCH:   return TR(SNT_END_TOUCH);
    case SNT_END_CMD:     return TR(SNT_END_CMD);
    case SNT_END_ARM:     return TR(SNT_END_ARM);
    case SNT_END_IOMCU:   return TR(SNT_END_IOMCU);
    case SNT_END_FAULT:   return TR(SNT_END_FAULT);
    case SNT_END_NSTOP:   return TR(SNT_END_NSTOP);
    case SNT_END_NERR:    return TR(SNT_END_NERR);
    default:              return "";
    }
}

const char *snt_why_text(snt_why_t why, unsigned k, char *buf, size_t n)
{
    const unsigned ch = (k < RCNODE_SRV_CH ? k : 0u) + 1u;
    switch (why) {
    case SNT_WHY_RUNNING:   snprintf(buf, n, "%s", TR(SNT_WHY_RUNNING)); break;
    case SNT_WHY_NO_NODE:   snprintf(buf, n, "%s", TR(SNT_WHY_NO_NODE)); break;
    case SNT_WHY_NO_STREAM: snprintf(buf, n, "%s", TR(SNT_WHY_NO_STREAM)); break;
    case SNT_WHY_STOPPED:   snprintf(buf, n, "%s", TR(SNT_WHY_STOPPED)); break;
    case SNT_WHY_NOT_SAFE:  snprintf(buf, n, "%s", TR(SNT_WHY_NOT_SAFE)); break;
    case SNT_WHY_NO_CHANS:  snprintf(buf, n, "%s", TR(SNT_WHY_NO_CHANS)); break;
    case SNT_WHY_NO_SLOT:   snprintf(buf, n, TR(SNT_WHY_NO_SLOT), ch); break;
    case SNT_WHY_BEC:       snprintf(buf, n, TR(SNT_WHY_BEC), ch); break;
    case SNT_WHY_NO_STEPS:  snprintf(buf, n, "%s", TR(SNT_WHY_NO_STEPS)); break;
    case SNT_WHY_NO_SET:    snprintf(buf, n, "%s", TR(SNT_WHY_NO_SET)); break;
    case SNT_WHY_LOG:       snprintf(buf, n, "%s", TR(SNT_WHY_LOG)); break;
    case SNT_WHY_OFF_LATE:  snprintf(buf, n, "%s", TR(SNODE_LOCK_OFF_LATE)); break;
    default:                snprintf(buf, n, "%s", ""); break;
    }
    return buf;
}

const char *snt_phase_name(const snt_t *t)
{
    if (t == NULL) {
        return "";
    }
    const bool all = t->group_all;
    switch ((snt_state_t)t->st) {
    case SNT_PREP:    return "prep";
    case SNT_ARM:     return "arm";
    case SNT_POWER:   return "power";
    case SNT_SET:     return "set";
    case SNT_SETTLE:  return "settle";
    case SNT_IDLE_PH: return "idle";
    case SNT_OUT:     return t->bo ? "brown-out" : all ? "move all" : "move one";
    case SNT_HOLD:    return all ? "hold all" : "hold one";
    case SNT_BACK:    return t->bo ? "brown-out back" : all ? "back all" : "back one";
    case SNT_END:     return "end";
    default:          return "";
    }
}

/* ------------------------------------------------------------------ CSV */

/**
 * @brief Append to a line.
 * @param buf The line.  @param n Its size.  @param at Its length so far.
 * @param fmt The format.  @return The new length, held to n - 1.
 */
static size_t put(char *buf, size_t n, size_t at, const char *fmt, ...)
    __attribute__((format(printf, 4, 5)));

static size_t put(char *buf, size_t n, size_t at, const char *fmt, ...)
{
    if (at + 1u >= n) {
        return at;
    }
    va_list ap;
    va_start(ap, fmt);
    const int w = vsnprintf(buf + at, n - at, fmt, ap);
    va_end(ap);
    if (w < 0) {
        return at;
    }
    const size_t end = at + (size_t)w;
    return end < n ? end : n - 1u;
}

size_t snt_csv_header(const snt_cfg_t *cfg, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return 0u;
    }
    buf[0] = '\0';
    size_t at = put(buf, n, 0u, "time (s);step (V);phase;moving;rail (V);vin (V);window;gap (ms)");
    for (unsigned k = 0; cfg != NULL && k < RCNODE_SRV_CH; ++k) {
        if ((cfg->chans & (1u << k)) != 0u) {
            const unsigned s = k + 1u;
            at = put(buf, n, at, ";s%u pulse (us);s%u current (A);s%u max (A);s%u voltage (V)",
                     s, s, s, s);
        }
    }
    return at;
}

size_t snt_csv_row(const snt_t *t, const srv_win_rec_t *r,
                   const srv_view_t *v, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return 0u;
    }
    buf[0] = '\0';
    if (t == NULL || r == NULL || v == NULL) {
        return 0u;
    }
    /* take() hands no window stamped before POWER; 0 for one anyway. */
    const uint32_t ms = (int32_t)(r->ms - t->run_ms) > 0 ? r->ms - t->run_ms : 0u;
    const bool moving = t->st == (uint8_t)SNT_OUT || t->st == (uint8_t)SNT_BACK;
    const uint16_t step = snt_step_mv(t);
    size_t at = put(buf, n, 0u, "%u.%03u;%u.%02u;%s;%u;%u.%03u;%u.%03u;%u;%u",
                    (unsigned)(ms / 1000u), (unsigned)(ms % 1000u),
                    (unsigned)(step / 1000u), (unsigned)((step % 1000u) / 10u),
                    snt_phase_name(t), moving ? 1u : 0u,
                    (unsigned)(v->f.rail_mv / 1000u), (unsigned)(v->f.rail_mv % 1000u),
                    (unsigned)(v->f.vin_mv / 1000u), (unsigned)(v->f.vin_mv % 1000u),
                    (unsigned)r->win.num, (unsigned)t->gap_ms);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((t->cfg.chans & (1u << k)) == 0u) {
            continue;
        }
        const rcnode_srv_ch_t *c = &r->win.ch[k];
        char a[12] = "";
        char x[12] = "";
        char u[12] = "";
        if ((r->win.have_i & (1u << k)) != 0u) {
            const int32_t m = c->mean_ma;
            const int32_t h = c->max_ma;
            (void)snprintf(a, sizeof(a), "%s%ld.%03ld", m < 0 ? "-" : "",
                           (long)((m < 0 ? -m : m) / 1000), (long)((m < 0 ? -m : m) % 1000));
            (void)snprintf(x, sizeof(x), "%s%ld.%03ld", h < 0 ? "-" : "",
                           (long)((h < 0 ? -h : h) / 1000), (long)((h < 0 ? -h : h) % 1000));
        }
        if ((r->win.have_v & (1u << k)) != 0u) {
            (void)snprintf(u, sizeof(u), "%u.%03u", (unsigned)(c->mean_mv / 1000u),
                           (unsigned)(c->mean_mv % 1000u));
        }
        if (c->out_us != 0u) {
            at = put(buf, n, at, ";%u;%s;%s;%s", (unsigned)c->out_us, a, x, u);
        } else {
            at = put(buf, n, at, ";;%s;%s;%s", a, x, u);
        }
    }
    return at;
}

/* --------------------------------------------------------------- report */

/**
 * @brief A current in words, "--" without a figure.
 * @param ok It holds one.  @param ma mA.  @param buf The text.  @param n Its size.
 * @return buf.
 */
static const char *amps(bool ok, int32_t ma, char *buf, size_t n)
{
    if (!ok) {
        snprintf(buf, n, "--");
        return buf;
    }
    return srvn_fmt_a(ma, buf, n);
}

/**
 * @brief A voltage in words, "--" for 0.
 * @param mv mV.  @param buf The text.  @param n Its size.  @return buf.
 */
static const char *volts(uint32_t mv, char *buf, size_t n)
{
    if (mv == 0u) {
        snprintf(buf, n, "--");
        return buf;
    }
    return srvn_fmt_v(mv, buf, n);
}

/**
 * @brief A limit in words: the figure, or OFF for 0.
 * @param ma mA.  @param buf The text.  @param n Its size.  @return buf.
 */
static const char *limit_a(uint32_t ma, char *buf, size_t n)
{
    if (ma == 0u) {
        snprintf(buf, n, "%s", TR(SNT_OFF));
        return buf;
    }
    return srvn_fmt_a((int32_t)ma, buf, n);
}

/**
 * @brief A verdict's word.
 * @param v snt_verdict_t.  @return The word.
 */
static const char *verdict_word(uint8_t v)
{
    switch ((snt_verdict_t)v) {
    case SNT_V_PASS:   return TR(SNT_V_PASS);
    case SNT_V_FAIL:   return TR(SNT_V_FAIL);
    case SNT_V_UNSEEN: return TR(SNT_V_UNSEEN);
    default:           return "--";
    }
}

/** @brief The report's walk: line @p want of it into @p buf. */
typedef struct {
    unsigned want;  /**< the line asked for */
    unsigned at;    /**< the line the walk is at */
    char    *buf;   /**< receives it */
    size_t   n;     /**< its size */
} walk_t;

/**
 * @brief The walk's next line: written when it is the one asked for.
 * @param w The walk.  @param fmt The format.
 * @return true when this was the line asked for: the walk stops.
 */
static bool line(walk_t *w, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

static bool line(walk_t *w, const char *fmt, ...)
{
    if (w->at++ != w->want) {
        return false;
    }
    va_list ap;
    va_start(ap, fmt);
    (void)vsnprintf(w->buf, w->n, fmt, ap);
    va_end(ap);
    return true;
}

/**
 * @brief The report's head: the device, the node, the file, the run's
 *        settings and what judges it.
 * @param t The run.  @param w The walk.  @return true when the line came.
 */
static bool head(const snt_t *t, walk_t *w)
{
    const snt_cfg_t *c = &t->cfg;
    char a[24];
    char b[24];
    char s[24];
    char x[40];
    char o[40];
    char steps[48] = "";
    size_t at = 0u;
    for (unsigned i = 0; i < t->n_steps; ++i) {
        at = put(steps, sizeof(steps), at, "%s%s", i > 0u ? " " : "",
                 srvn_fmt_v(t->steps[i].mv, x, sizeof(x)));
    }
    const char *dut = settings_text(SET_TEXT_DUT_NAME);
    const char *move = c->move == (uint8_t)SNT_MOVE_ONE ? TR(SNT_MOVE_ONE)
                       : c->move == (uint8_t)SNT_MOVE_ALL ? TR(SNT_MOVE_ALL)
                                                          : TR(SNT_MOVE_BOTH);
    const char *rule = t->stall_rule == 2u ? TR(SNT_RULE_TAKEN)
                       : t->stall_rule == 3u ? TR(SNT_RULE_REFUSED)
                                             : TR(SNT_RULE_UNKNOWN);
    char sag[24];
    if (c->sag_mv == 0u) {
        snprintf(sag, sizeof(sag), "%s", TR(SNT_OFF));
    } else {
        (void)srvn_fmt_v(c->sag_mv, sag, sizeof(sag));
    }
    return line(w, "%s", TR(SNT_REP_TITLE))
           || line(w, TR(SNT_REP_DUT), (dut != NULL && dut[0] != '\0') ? dut : "--")
           || line(w, TR(SNT_REP_NODE), t->node[0] != '\0' ? t->node : "--",
                   (unsigned)t->minor)
           || line(w, TR(SNT_REP_FILE), t->file[0] != '\0' ? t->file : "--")
           || line(w, TR(SNT_REP_CHANS), srvn_ranges(c->chans, x, sizeof(x)))
           || line(w, TR(SNT_REP_PORTS_OFF),
                   t->ports_off != 0u ? srvn_ranges(t->ports_off, o, sizeof(o)) : "--")
           || line(w, TR(SNT_REP_STEPS), steps, move,
                   c->hv ? TR(SNT_ON) : TR(SNT_OFF))
           || line(w, TR(SNT_REP_LIMITS), limit_a(c->idle_max_ma, a, sizeof(a)),
                   limit_a(c->hold_max_ma, b, sizeof(b)),
                   srvn_fmt_a((int32_t)c->stall_ma, s, sizeof(s)), sag)
           || line(w, TR(SNT_REP_RULE), rule)
           || line(w, "%s", TR(SNT_REP_TRAVEL))
           || line(w, "%s", "");
}

/**
 * @brief One step's lines: the rail, then a line a channel.
 * @param t The run.  @param s The step.  @param w The walk.
 * @return true when the line came.
 */
static bool step_lines(const snt_t *t, const snt_step_t *s, walk_t *w)
{
    char v[16];
    char r[16];
    char a[16];
    char g[16];
    if (line(w, TR(SNT_REP_STEP), srvn_fmt_v(s->mv, v, sizeof(v)),
             volts(s->rail_low_mv, r, sizeof(r)), srvn_fmt_a(s->total_ma, a, sizeof(a)),
             srvn_fmt_v(s->sag_mv, g, sizeof(g)))) {
        return true;
    }
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((t->cfg.chans & (1u << k)) == 0u) {
            continue;
        }
        const snt_cell_t *c = &s->c[k];
        char i[16];
        char h[16];
        char p[16];
        char l[16];
        /* 0mV is a reading: low_ok, not the value, says none. */
        const char *low = c->low_ok ? srvn_fmt_v(c->low_mv, l, sizeof(l)) : volts(0u, l, sizeof(l));
        if (line(w, TR(SNT_REP_CELL), k + 1u, amps(c->idle_ok, c->idle_ma, i, sizeof(i)),
                 amps(c->hold_ok, c->hold_ma, h, sizeof(h)),
                 amps(true, c->peak_ma, p, sizeof(p)), low,
                 (unsigned)c->seen, (unsigned)c->moves)) {
            return true;
        }
    }
    return false;
}

/**
 * @brief A channel's verdict line with its reasons.
 * @param t The run.  @param k The channel.  @param w The walk.
 * @return true when the line came.
 */
static bool verdict_line(const snt_t *t, unsigned k, walk_t *w)
{
    char why[192] = "";
    size_t at = 0u;
    const uint8_t f = t->fails[k];
    if ((f & SNT_F_IDLE) != 0u) {
        at = put(why, sizeof(why), at, ": %s", TR(SNT_FAIL_IDLE));
    }
    if ((f & SNT_F_HOLD) != 0u) {
        at = put(why, sizeof(why), at, "%s%s", at > 0u ? ", " : ": ", TR(SNT_FAIL_HOLD));
    }
    if ((f & SNT_F_STALL) != 0u) {
        at = put(why, sizeof(why), at, "%s%s", at > 0u ? ", " : ": ", TR(SNT_FAIL_STALL));
    }
    if (f == 0u && t->verdict[k] == (uint8_t)SNT_V_UNSEEN) {
        (void)put(why, sizeof(why), at, ": %s", TR(SNT_FAIL_UNSEEN));
    }
    return line(w, "S%u %s%s", k + 1u, verdict_word(t->verdict[k]), why);
}

bool snt_report_line(const snt_t *t, unsigned i, char *buf, size_t n)
{
    if (t == NULL || buf == NULL || n == 0u) {
        return false;
    }
    buf[0] = '\0';
    walk_t w = { i, 0u, buf, n };
    if (head(t, &w)) {
        return true;
    }
    for (unsigned s = 0; s < t->n_steps; ++s) {
        if (t->steps[s].run && step_lines(t, &t->steps[s], &w)) {
            return true;
        }
    }
    if (line(&w, "%s", "")) {
        return true;
    }
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((t->cfg.chans & (1u << k)) != 0u && verdict_line(t, k, &w)) {
            return true;
        }
    }
    const bool any = t->steps[0].run;
    if (line(&w, TR(SNT_REP_RUN), !any ? "--" : t->run_fail ? TR(SNT_V_FAIL) : TR(SNT_V_PASS),
             t->sag_fail ? TR(SNT_REP_SAG_FAIL) : "")) {
        return true;
    }
    for (unsigned k = 0; t->n_bo > 0u && k < RCNODE_SRV_CH; ++k) {
        if ((t->cfg.chans & (1u << k)) == 0u) {
            continue;
        }
        char v[16];
        const bool walked = t->bo_done == t->n_bo
                            || (t->end == (uint8_t)SNT_END_DONE && t->bo_done > 0u);
        bool full;
        if (t->bo_mv[k] != 0u) {
            full = line(&w, TR(SNT_REP_BO_GONE), k + 1u, srvn_fmt_v(t->bo_mv[k], v, sizeof(v)));
        } else if (walked) {
            full = line(&w, TR(SNT_REP_BO_KEPT), k + 1u);
        } else if (t->bo_done == 0u) {
            full = line(&w, TR(SNT_REP_BO_NONE), k + 1u);
        } else {
            full = line(&w, TR(SNT_REP_BO_PART), k + 1u, srvn_fmt_v(t->bo_low_mv, v, sizeof(v)));
        }
        if (full) {
            return true;
        }
    }
    if (line(&w, TR(SNT_REP_GAPS), (unsigned)t->lates, (unsigned)t->lost,
             (unsigned)t->rows_dropped)) {
        return true;
    }
    if (t->end == (uint8_t)SNT_END_DONE) {
        return line(&w, TR(SNT_REP_ENDED), snt_end_text(SNT_END_DONE));
    }
    char end[96];
    if (t->end_ch != 0u) {
        snprintf(end, sizeof(end), "%s S%u", snt_end_text((snt_end_t)t->end),
                 (unsigned)t->end_ch);
    } else {
        snprintf(end, sizeof(end), "%s", snt_end_text((snt_end_t)t->end));
    }
    return line(&w, TR(SNT_REP_ABORTED), end);
}

/* -------------------------------------------------------------- hand-out */

uint8_t snt_peek(snt_t *t, const char **text)
{
    if (text != NULL) {
        *text = "";
    }
    if (t == NULL) {
        return SNT_OUT_NONE;
    }
    for (;;) {
        switch ((snt_fo_t)t->out_st) {
        case SNT_FO_OPEN:
            return SNT_OUT_OPEN;
        case SNT_FO_HEAD:
            (void)snt_csv_header(&t->cfg, t->line, sizeof(t->line));
            break;
        case SNT_FO_ROWS:
            if (t->rows_n > 0u) {
                if (text != NULL) {
                    *text = t->rows[t->rows_head];
                }
                return SNT_OUT_CSV;
            }
            if (!t->files_end) {
                return SNT_OUT_NONE;
            }
            t->out_st = (uint8_t)SNT_FO_REPORT;
            t->rep_line = 0u;
            continue;
        case SNT_FO_REPORT:
            if (!snt_report_line(t, t->rep_line, t->line, sizeof(t->line))) {
                t->out_st = (uint8_t)SNT_FO_END;
                continue;
            }
            if (text != NULL) {
                *text = t->line;
            }
            return SNT_OUT_TXT;
        case SNT_FO_END:
            return SNT_OUT_END;
        default:
            return SNT_OUT_NONE;
        }
        if (text != NULL) {
            *text = t->line;
        }
        return SNT_OUT_CSV;
    }
}

void snt_pop(snt_t *t)
{
    if (t == NULL) {
        return;
    }
    switch ((snt_fo_t)t->out_st) {
    case SNT_FO_OPEN:
        t->out_st = (uint8_t)SNT_FO_HEAD;
        break;
    case SNT_FO_HEAD:
        t->out_st = (uint8_t)SNT_FO_ROWS;
        break;
    case SNT_FO_ROWS:
        if (t->rows_n > 0u) {
            t->rows_head = (uint8_t)((t->rows_head + 1u) % SNT_ROWS);
            --t->rows_n;
        }
        break;
    case SNT_FO_REPORT:
        ++t->rep_line;
        break;
    case SNT_FO_END:
        t->out_st = (uint8_t)SNT_FO_NONE;
        break;
    default:
        break;
    }
}

void snt_set_file(snt_t *t, const char *name)
{
    if (t != NULL) {
        (void)snprintf(t->file, sizeof(t->file), "%s", name != NULL ? name : "");
    }
}
