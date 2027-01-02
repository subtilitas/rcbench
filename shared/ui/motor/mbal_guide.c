/**
 * @file
 * @brief MOTOR & ESC > BALANCE's step line.  See mbal_guide.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "mbal_guide.h"

#include <stdio.h>
#include <string.h>

#include "balance_screen.h"
#include "motor_balance.h"
#include "ui_text.h"

/**
 * @brief A step without a run or a key.
 * @param kind mbg_kind_t.
 * @return The step.
 */
static mbg_step_t plain(uint8_t kind)
{
    return (mbg_step_t){ .kind = kind, .step = 0u, .slot = -1,
                         .why = 0u, .key = -1 };
}

/**
 * @brief Every run taken: the correction, nothing to add, or CLEAR.
 * @param method nb_method_t.  @param solved The runs have a solution.
 * @param status Its status.
 * @return The step.
 */
static mbg_step_t finished(uint8_t method, bool solved, uint8_t status)
{
    mbg_step_t st = plain(MBG_REDO);
    st.why = solved ? status : (uint8_t)MBG_UNSOLVED;
    st.key = MBAL_KEY_CLEAR;
    if (!solved) {
        return st;
    }
    if (method == NB_THREE_RUNS) {
        if (status == VIBE_THREE_OK) {
            st.kind = MBG_DONE;
        } else if (status == VIBE_THREE_BELOW_TARGET) {
            st.kind = MBG_NOTHING;
        }
    } else if (status == VIBE_SOLVE_OK || status == VIBE_SOLVE_WEAK) {
        st.kind = MBG_DONE;
    }
    if (st.kind != MBG_REDO) {
        st.key = -1;
    }
    return st;
}

mbg_step_t mbg_derive(const nb_reading_t *r, const nb_session_t *s,
                      bool solved, uint8_t status)
{
    if (s == NULL) {
        return plain(MBG_NO_NODE);
    }
    const int slots = (int)nb_slots(s->method);
    int next = -1;
    for (int i = 0; i < slots; ++i) {
        if (s->cap[i].state != NB_CAP_DONE) {
            next = i;
            break;
        }
    }
    /* Runs an unbind kept keep their correction.  A capture under way is
     * a run not yet DONE, so every run done means none runs. */
    if (next < 0) {
        return finished(s->method, solved, status);
    }
    if (r == NULL || r->live == NB_LIVE_SIMULATED) {
        mbg_step_t st = plain(MBG_NO_NODE);
        st.key = MBAL_KEY_BIND;
        return st;
    }
    for (int i = 0; i < slots; ++i) {
        if (s->taking == i) {
            mbg_step_t st = plain(MBG_TAKING);
            st.slot = (int16_t)i;
            st.step = (uint8_t)(2 + i);
            return st;
        }
    }
    if (r->live != NB_LIVE_FRESH) {
        return plain(MBG_NO_REPORT);
    }
    mbg_step_t st = plain(MBG_TAKE);
    st.slot = (int16_t)next;
    st.step = (uint8_t)(2 + next);
    st.key = (int16_t)(MBAL_KEY_TAKE0 + next);
    if (s->cap[next].state == NB_CAP_FAILED) {
        st.kind = MBG_RETRY;
        st.step = 0u;
        st.why = s->cap[next].fail;
        if (st.why == NB_FAIL_NO_PHASE) {
            st.key = MBAL_KEY_FOUR;   /* the text names 4 RUNS */
        }
        return st;
    }
    /* Two runs need the angle: a turning rotor without it is no-index. */
    if (s->method == NB_TWO_RUNS && r->valid && !r->phase) {
        st.kind = MBG_NEED_INDEX;
        st.step = 0u;
        st.slot = -1;
        st.key = MBAL_KEY_FOUR;
        return st;
    }
    if (next == 0 && !r->valid) {
        st.kind = MBG_SETUP;
        st.step = 1u;
        st.slot = -1;
        st.key = -1;
    }
    return st;
}

/** @brief The TAKE keys' labels of three runs, by run. */
static const ui_text_id_t k_slot3[3] = {
    TX_MB_SLOT_BARE, TX_MB_SLOT_STRIP_A, TX_MB_SLOT_STRIP_B,
};

const char *mbg_slot_label(uint8_t method, int slot, char *out, size_t n)
{
    if (method == NB_THREE_RUNS && slot >= 0 && slot < 3) {
        snprintf(out, n, "%s", ui_tr(k_slot3[slot]));
    } else if (slot <= 0) {
        snprintf(out, n, "%s", TR(MB_SLOT_BASE));
    } else {
        snprintf(out, n, TR(MB_SLOT_TRIAL), ((slot - 1) * 120) & 0x1FF);
    }
    return out;
}

/**
 * @brief A mass in g as "%u.%02u" arguments, rounded to 0.01g.
 * @param g The mass.  @param whole Receives the grams.  @param cg The
 *        hundredths.
 */
static void grams(float g, unsigned *whole, unsigned *cg)
{
    const unsigned c = g > 0.0f ? (unsigned)(g * 100.0f + 0.5f) : 0u;
    *whole = c / 100u;
    *cg = c % 100u;
}

/**
 * @brief The next run's line: its number, where the mass goes, its key.
 * @param st The step.  @param f The rest.  @param key The key's label.
 * @param out The text.  @param n Its size.
 */
static void take_text(const mbg_step_t *st, const mbg_fmt_t *f,
                      const char *key, char *out, size_t n)
{
    const unsigned no = st->step;
    const bool edf = f->rotor == ROTOR_EDF;
    unsigned g, cg;
    grams(f->trial_g, &g, &cg);
    const char *thr = f->limit ? TR(MBG_THR_LIMIT) : TR(MBG_THR_SAME);
    if (st->slot == 0) {
        snprintf(out, n, TR(MBG_TAKE_BASE), no, key);
    } else if (f->method == NB_THREE_RUNS) {
        snprintf(out, n, st->slot == 1 ? TR(MBG_TAKE_STRIP_A)
                                       : TR(MBG_TAKE_STRIP_B), no, thr, key);
    } else if (st->slot == 1) {
        snprintf(out, n, edf ? TR(MBG_TAKE_TRIAL0_EDF) : TR(MBG_TAKE_TRIAL0),
                 no, g, cg, thr, key);
    } else {
        snprintf(out, n, edf ? TR(MBG_TAKE_TRIALN_EDF) : TR(MBG_TAKE_TRIALN),
                 no, (unsigned)((st->slot - 1) * 120), thr, key);
    }
}

/**
 * @brief Every run taken: the correction with where it goes, or why none.
 * @param st The step.  @param f The rest.
 * @param out The text.  @param n Its size.
 */
static void end_text(const mbg_step_t *st, const mbg_fmt_t *f, char *out,
                     size_t n)
{
    const bool three = f->method == NB_THREE_RUNS;
    unsigned g, cg;
    if (st->kind == MBG_NOTHING) {
        snprintf(out, n, "%s", TR(MBG_NOTHING));
    } else if (st->kind == MBG_DONE && three && f->three != NULL) {
        grams(f->three->mass, &g, &cg);
        const unsigned x10 = (unsigned)(f->three->ratio * 10.0f + 0.5f);
        snprintf(out, n, TR(MBG_DONE3), g, cg,
                 f->three->blade == VIBE_THREE_BLADE_B ? "B" : "A",
                 x10 / 10u, x10 % 10u);
    } else if (st->kind == MBG_DONE && !three && f->sol != NULL) {
        const int deg = (int)(f->sol->deg + 0.5f) % 360;
        grams(f->sol->mass, &g, &cg);
        if (f->rotor == ROTOR_EDF) {
            snprintf(out, n, TR(MBG_DONE_HUB), g, cg, deg & 0x1FF);
        } else {
            int lo, hi;
            nb_nearest_blades(f->sol->deg, f->blades, &lo, &hi);
            /* Bounded so the compiler can see it: both are 1..12. */
            snprintf(out, n, TR(MBG_DONE), g, cg, lo & 0xFF, hi & 0xFF);
        }
    } else if (st->why == VIBE_SOLVE_NO_EFFECT && !three) {
        snprintf(out, n, "%s", TR(MBG_REDO_NO_EFFECT));
    } else if (st->why == VIBE_SOLVE_INCONSISTENT && !three) {
        snprintf(out, n, "%s", TR(MBG_REDO_INCONSISTENT));
    } else if (st->why == VIBE_THREE_WEAK && three) {
        snprintf(out, n, "%s", TR(MBG_REDO_STRIP_LIGHT));
    } else if (st->why == VIBE_THREE_INCONSISTENT && three) {
        snprintf(out, n, "%s", TR(MBG_REDO_DISAGREE));
    } else {
        snprintf(out, n, "%s", TR(MBG_REDO_BAD));
    }
}

/**
 * @brief A failed run's line: its reason and its key again.  Each format
 *        in its own call, so tools/check_formats.py sees every one.
 * @param why nb_fail_t.  @param f The rest.  @param key The key's
 *        label.  @param out The text.  @param n Its size.
 */
static void retry_text(uint8_t why, const mbg_fmt_t *f, const char *key,
                       char *out, size_t n)
{
    char base[24];
    switch (why) {
    case NB_FAIL_STALE:
        snprintf(out, n, TR(MBG_RE_STALE), key);
        break;
    case NB_FAIL_NO_REV:
        snprintf(out, n, TR(MBG_RE_NO_REV), key);
        break;
    case NB_FAIL_NO_PHASE:
        snprintf(out, n, "%s", TR(MBG_RE_NO_PHASE));
        break;
    case NB_FAIL_RPM_BASE:
        (void)mbg_slot_label(f->method, 0, base, sizeof(base));
        if (f->rpm == MBG_RPM_PACK) {
            snprintf(out, n, TR(MBG_RE_RPM_PACK), base, key);
        } else if (f->rpm == MBG_RPM_SHORT) {
            snprintf(out, n, TR(MBG_RE_RPM_LIMIT), base, key);
        } else if (f->rpm == MBG_RPM_OVER) {
            snprintf(out, n, TR(MBG_RE_RPM_OVER), base, key);
        } else {
            snprintf(out, n, TR(MBG_RE_RPM_BASE), base, key);
        }
        break;
    case NB_FAIL_SENSOR:
        snprintf(out, n, TR(MBG_RE_SENSOR), key);
        break;
    case NB_FAIL_CLIPPED:
        snprintf(out, n, TR(MBG_RE_CLIPPED), key);
        break;
    case NB_FAIL_RPM_RANGE:
        snprintf(out, n, TR(MBG_RE_RPM_RANGE), key);
        break;
    case NB_FAIL_INDEX:
        snprintf(out, n, TR(MBG_RE_INDEX), key);
        break;
    case NB_FAIL_RPM_NEEDED:
        snprintf(out, n, TR(MBG_RE_RPM_NEEDED), key);
        break;
    case NB_FAIL_RESTART:
        snprintf(out, n, TR(MBG_RE_RESTART), key);
        break;
    case NB_FAIL_RPM:
    case NB_FAIL_NONE:
    default:
        snprintf(out, n, TR(MBG_RE_RPM), key);
        break;
    }
}

const char *mbg_text(const mbg_step_t *st, const mbg_fmt_t *f, char *out,
                     size_t n)
{
    if (out == NULL || n == 0u) {
        return out;
    }
    out[0] = '\0';
    if (st == NULL || f == NULL) {
        return out;
    }
    char key[24];
    (void)mbg_slot_label(f->method, st->slot, key, sizeof(key));
    switch (st->kind) {
    case MBG_NO_NODE:
        snprintf(out, n, "%s", TR(MB_NO_NODE));
        break;
    case MBG_NO_REPORT:
        snprintf(out, n, "%s", TR(MBG_NO_REPORT));
        break;
    case MBG_SETUP:
        snprintf(out, n, "%s", TR(MBG_SETUP));
        break;
    case MBG_NEED_INDEX:
        snprintf(out, n, "%s", TR(MBG_NEED_INDEX));
        break;
    case MBG_TAKE:
        take_text(st, f, key, out, n);
        break;
    case MBG_TAKING:
        snprintf(out, n, TR(MBG_TAKING), key, (unsigned)f->taken,
                 (unsigned)NB_CAP_REPORTS);
        break;
    case MBG_RETRY:
        retry_text(st->why, f, key, out, n);
        break;
    case MBG_DONE:
    case MBG_NOTHING:
    case MBG_REDO:
        end_text(st, f, out, n);
        break;
    default:
        break;
    }
    return out;
}
