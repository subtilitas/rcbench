/**
 * @file
 * @brief The balance node's texts and its one instance on the panel
 *        (node_balance.h); the session itself is nb_core.c.
 *
 * SPDX-License-Identifier: MIT
 */

#include "node_balance.h"

#include <stdio.h>
#include <string.h>

#include "settings.h"
#include "ui_screen.h"
#include "ui_text.h"

/* nb_core.h and bal_ctl.h name one stale limit. */
_Static_assert(NB_STALE_MS == BAL_STALE_MS, "one stale rule");

const char *nb_quality_text(nb_quality_t q)
{
    switch (q) {
    case NB_Q_SENSOR:     return TR(NB_Q_SENSOR);
    case NB_Q_CLIPPED:    return TR(NB_Q_CLIPPED);
    case NB_Q_RPM_RANGE:  return TR(NB_Q_RPM_RANGE);
    case NB_Q_INDEX_LOST: return TR(NB_Q_INDEX_LOST);
    case NB_Q_RPM_NEEDED: return TR(NB_Q_RPM_NEEDED);
    case NB_Q_NO_INDEX:   return TR(NB_Q_NO_INDEX);
    case NB_Q_NO_REV:     return TR(NB_Q_NO_REV);
    case NB_Q_SETTLING:   return TR(NB_Q_SETTLING);
    case NB_Q_NO_PHASE:   return TR(NB_Q_NO_PHASE);
    case NB_Q_GOOD:       return TR(NB_Q_GOOD);
    case NB_Q_FAIR:       return TR(NB_Q_FAIR);
    case NB_Q_POOR:       return TR(NB_Q_POOR);
    case NB_Q_NONE:
    case NB_Q_COUNT:
    default:              return "--";
    }
}

const char *nb_fmt_mag(const nb_reading_t *r, char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return "";
    }
    if (r == NULL || r->live != NB_LIVE_FRESH || !r->valid) {
        snprintf(out, n, "--");
    } else if (r->counts) {
        snprintf(out, n, TR(NB_COUNTS), (unsigned)r->mag);
    } else {
        snprintf(out, n, "%.2fg", (double)r->mag);
    }
    return out;
}

const char *nb_fmt_deg(const nb_reading_t *r, char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return "";
    }
    if (r == NULL || r->live != NB_LIVE_FRESH || !r->phase) {
        snprintf(out, n, "--");
    } else {
        snprintf(out, n, "%d°", (int)(r->deg + 0.5f) % 360);
    }
    return out;
}

const char *nb_fmt_rpm(const nb_reading_t *r, char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return "";
    }
    if (r == NULL || r->live != NB_LIVE_FRESH || r->rpm == 0u) {
        snprintf(out, n, "--");
    } else {
        snprintf(out, n, "%urpm", (unsigned)r->rpm);
    }
    return out;
}

/* ------------------------------------------- the panel's one instance */

/** @brief The panel's instance: UI task only. */
static struct {
    nb_reading_t    live;       /**< the reading shown */
    nb_session_t    ses;        /**< the captures */
    bool            init;       /**< ses was set up */
    uint32_t        rev;        /**< the reading's own revision */
    uint32_t        res_rev;    /**< the solution's and the row's revision */
    bool            solved;     /**< sol holds the ready captures' solution */
    vibe_solution_t sol;        /**< that solution; two and four runs */
    vibe_three_t    three;      /**< three runs: their solution */
    uint8_t         sol_method; /**< the method the solution is of */
    float           trial_g;    /**< its trial mass */
    bool            csv_due;    /**< its CSV row is not taken yet */
    uint8_t         csv;        /**< nb_csv_t of the last row taken */
    uint32_t        csv_seq;    /**< that row's number */
    bool            ctx_init;   /**< the context below is recorded */
    bool            on;         /**< BALANCE NODE ON, as last seen */
    char            addr[BAL_ADDR_MAX]; /**< the last bound node, "" none */
    uint32_t        boots;      /**< its restarts, as last seen */
    int             blades;     /**< BLADES, as last seen */
    int             rotor;      /**< the rotor, as last seen */
} s_nb; /**< the panel's instance: UI task only */

/** @brief Set up on first use. */
static void nb_once(void)
{
    if (!s_nb.init) {
        nb_init(&s_nb.ses);
        s_nb.init = true;
    }
}

void node_balance_reset(void)
{
    memset(&s_nb, 0, sizeof(s_nb));
    nb_once();
}

/**
 * @brief Whether two readings show the same.
 * @param a One.  @param b The other.
 * @return true when every member is equal.
 */
static bool same_reading(const nb_reading_t *a, const nb_reading_t *b)
{
    return a->live == b->live && a->word == b->word && a->counts == b->counts
           && a->valid == b->valid && a->phase == b->phase
           && a->mag == b->mag && a->deg == b->deg && a->rpm == b->rpm
           && a->quality == b->quality;
}

/**
 * @brief The solution kept in step with the captures and the trial mass:
 *        solved again, with a new CSV row due, when the captures became
 *        ready, SET_BAL_TRIAL differs from the solution's trial mass or
 *        the method differs from the solution's;
 *        dropped when the captures are no longer ready.
 */
static void refresh(void)
{
    nb_once();
    const bool ready = nb_ready(&s_nb.ses);
    const float trial = settings_get(SET_BAL_TRIAL);
    if (ready && (!s_nb.solved || trial != s_nb.trial_g
                  || s_nb.ses.method != s_nb.sol_method)) {
        s_nb.trial_g = trial;
        s_nb.sol_method = s_nb.ses.method;
        s_nb.solved = s_nb.ses.method == NB_THREE_RUNS
                          ? nb_solve3(&s_nb.ses, trial, &s_nb.three)
                          : nb_solve(&s_nb.ses, trial, &s_nb.sol);
        s_nb.csv_due = s_nb.solved;
        s_nb.csv = NB_CSV_NONE;
        ++s_nb.res_rev;
    } else if (!ready && s_nb.solved) {
        s_nb.solved = false;
        s_nb.csv_due = false;
        s_nb.csv = NB_CSV_NONE;
        ++s_nb.res_rev;
    }
}

void node_balance_context(const nb_context_t *c)
{
    if (c == NULL) {
        return;
    }
    nb_once();
    const char *addr = c->addr != NULL ? c->addr : "";
    /* Unbound keeps the last node: only another node's bind clears. */
    const bool other = addr[0] != '\0' && s_nb.addr[0] != '\0'
                       && strncmp(addr, s_nb.addr, sizeof(s_nb.addr)) != 0;
    const bool changed = c->on != s_nb.on || other || c->boots != s_nb.boots
                         || c->blades != s_nb.blades
                         || c->rotor != s_nb.rotor;
    if (s_nb.ctx_init && changed) {
        /* The band says so when BLADES or the rotor emptied runs taken:
         * from the clear itself, so a "+" and a "-" in one frame say
         * nothing. */
        bool held = false;
        for (unsigned i = 0; i < NB_SLOTS; ++i) {
            held = held || s_nb.ses.cap[i].state != NB_CAP_EMPTY;
        }
        if (held && c->blades != s_nb.blades) {
            ui_router_set_alert(TR(MB_CLEARED_BLADES));
        } else if (held && c->rotor != s_nb.rotor) {
            ui_router_set_alert(TR(MB_CLEARED_ROTOR));
        }
        nb_clear(&s_nb.ses);
    }
    /* Three runs need the two blades 180 degrees apart. */
    if (c->blades != 2 && s_nb.ses.method == NB_THREE_RUNS) {
        nb_set_method(&s_nb.ses, NB_FOUR_RUNS);
    }
    s_nb.ctx_init = true;
    s_nb.on = c->on;
    if (addr[0] != '\0') {
        snprintf(s_nb.addr, sizeof(s_nb.addr), "%s", addr);
    }
    s_nb.boots = c->boots;
    s_nb.blades = c->blades;
    s_nb.rotor = c->rotor;
    refresh();
}

void node_balance_feed(bool present, const rcnode_bal_report_t *r,
                       uint32_t age_ms)
{
    nb_once();
    nb_reading_t next;
    nb_read(present, r, age_ms, &next);
    if (!same_reading(&next, &s_nb.live)) {
        s_nb.live = next;
        ++s_nb.rev;
    }
    nb_feed(&s_nb.ses, present, r, age_ms);
    refresh();
}

void node_balance_output(uint16_t out)
{
    nb_once();
    nb_output(&s_nb.ses, out);
}

void node_balance_reference(rpm_limit_ref_t *out)
{
    nb_once();
    out->seq = nb_reference(&s_nb.ses, &out->throttle, &out->rpm);
}

const nb_reading_t *node_balance_live(void)
{
    return &s_nb.live;
}

bool node_balance_source(void)
{
    return s_nb.live.live != NB_LIVE_SIMULATED;
}

nb_session_t *node_balance_session(void)
{
    nb_once();
    return &s_nb.ses;
}

uint32_t node_balance_rev(void)
{
    return s_nb.rev + s_nb.ses.rev + s_nb.res_rev;
}

uint32_t node_balance_result_rev(void)
{
    return s_nb.ses.rev + s_nb.res_rev;
}

bool node_balance_result(vibe_solution_t *out, float *trial_g)
{
    /* A run taken again, CLEAR or a new trial mass since the last frame. */
    refresh();
    if (!s_nb.solved || s_nb.ses.method == NB_THREE_RUNS) {
        return false;
    }
    if (out != NULL) {
        *out = s_nb.sol;
    }
    if (trial_g != NULL) {
        *trial_g = s_nb.trial_g;
    }
    return true;
}

bool node_balance_result3(vibe_three_t *out, float *strip_g)
{
    refresh();
    if (!s_nb.solved || s_nb.ses.method != NB_THREE_RUNS) {
        return false;
    }
    if (out != NULL) {
        *out = s_nb.three;
    }
    if (strip_g != NULL) {
        *strip_g = s_nb.trial_g;
    }
    return true;
}

size_t node_balance_take_csv(int blades, char *out, size_t n)
{
    refresh();
    if (!s_nb.csv_due) {
        return 0u;
    }
    const size_t len = s_nb.ses.method == NB_THREE_RUNS
                           ? nb_csv_row3(&s_nb.ses, s_nb.trial_g, &s_nb.three,
                                         out, n)
                           : nb_csv_row(&s_nb.ses, s_nb.trial_g, &s_nb.sol,
                                        blades, out, n);
    if (len > 0u) {
        s_nb.csv_due = false;
        s_nb.csv = NB_CSV_WAITING;
        ++s_nb.csv_seq;
        ++s_nb.res_rev;
    }
    return len;
}

uint32_t node_balance_csv_seq(void)
{
    return s_nb.csv_seq;
}

void node_balance_csv_done(uint32_t seq, bool ok)
{
    if (seq != s_nb.csv_seq || s_nb.csv != NB_CSV_WAITING) {
        return;
    }
    s_nb.csv = ok ? NB_CSV_WRITTEN : NB_CSV_FAILED;
    ++s_nb.res_rev;
}

nb_csv_t node_balance_csv_state(void)
{
    return (nb_csv_t)s_nb.csv;
}
