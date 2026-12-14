/**
 * @file node_bui.c
 * @brief The bench-style screens' state and taps (node_bui.h): which
 *        screen shows, what a tap on a target does, SETUP's copy, SAVE,
 *        the leave, the keypad's and the keyboard's typing, CALIBRATE's
 *        steps and the notices.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_bui_int.h"

#include <stdio.h>
#include <string.h>

#include "ncore_role.h"

void nb_init(nb_t *s, const nst_vals_t *vals, uint8_t role, uint8_t offered,
             const nscan_part_t *parts, size_t n_parts, uint8_t geo,
             uint32_t now_ms)
{
    if (s == NULL || vals == NULL) {
        return;
    }
    memset(s, 0, sizeof *s);
    s->scr = NB_BOOT;
    s->geo = geo < NUI_GEO_N ? geo : NUI_GEO_ROUND;
    s->role = role;
    s->role_edit = role;
    for (uint8_t r = 1u; r < 8u && s->n_roles < NRF_ROLES; ++r) {
        if ((offered & NCORE_ROLE_BIT(r)) != 0u) {
            s->roles[s->n_roles++] = r;
        }
    }
    s->t_start = now_ms;
    s->t_input = now_ms;
    s->vals = *vals;
    s->edit = *vals;
    s->parts = parts;
    s->n_parts = n_parts;
    naf_set_default(&s->aset);
    s->aedit = s->aset;
}

void nb_turns(nb_t *s, bool on)
{
    if (s != NULL) {
        s->turns = on;
    }
}

void nb_frame(nb_t *s, uint8_t geo)
{
    if (s != NULL && geo < NUI_GEO_N) {
        s->geo = geo;
    }
}

bool nb_turnable(const nb_t *s)
{
    return s != NULL && s->turns
           && (s->scr == NB_BOOT || s->scr == NB_HOME || s->scr == NB_CAL);
}

/** @brief ORIENTATION in force where the screen turns.  @param s the state
 *  @return NST_TURN_*; one out of range reads as NST_TURN_NONE */
static uint8_t turn_set(const nb_t *s)
{
    return s->turns && s->vals.turn < NST_TURN_N ? s->vals.turn
                                                 : (uint8_t)NST_TURN_NONE;
}

uint8_t nb_turn(const nb_t *s)
{
    if (!nb_turnable(s)) {
        return NST_TURN_NONE;
    }
    return s->scr == NB_CAL ? s->cal.turn : turn_set(s);
}

bool nb_in_setup(const nb_t *s)
{
    return s != NULL && s->scr >= NB_HUB;
}

void nb_vals(nb_t *s, const nst_vals_t *vals)
{
    if (s != NULL && vals != NULL && !nb_in_setup(s)) {
        s->vals = *vals;
    }
}

void nb_aset(nb_t *s, const naf_set_t *set)
{
    if (s != NULL && set != NULL && !nb_in_setup(s)) {
        s->aset = *set;
    }
}

/** @brief The role's home: the boot screen in a role without one.
 *  @param s the state @return nb_screen_t */
static uint8_t home_of(const nb_t *s)
{
    return s->role == RCNODE_ROLE_POWER || s->role == RCNODE_ROLE_ANGLE
               ? NB_HOME : NB_BOOT;
}

/** @brief A notice from now.  @param s the state @param note nb_note_t
 *  @param now the clock */
static void notice(nb_t *s, uint8_t note, uint32_t now)
{
    s->note = note;
    s->note_ms = now;
}

nrf_act_t nb_tick(nb_t *s, uint32_t now_ms, bool linked)
{
    if (s == NULL) {
        return NRF_ACT_NONE;
    }
    if (s->note != NB_N_NONE && now_ms - s->note_ms >= NAF_MSG_MS) {
        s->note = NB_N_NONE;
    }
    if (s->scr == NB_BOOT && home_of(s) == NB_HOME
        && (linked || now_ms - s->t_start >= NB_BOOT_MS)) {
        s->scr = NB_HOME;
        return NRF_ACT_NONE;
    }
    /* CALIBRATE waits for the board to be turned: no idle end there. */
    const bool idle = s->scr != NB_CAL
                      && now_ms - s->t_input >= NB_IDLE_MS;
    if (nb_in_setup(s) && (linked || idle)) {
        s->scr = home_of(s);
        return NRF_ACT_LEAVE;
    }
    return NRF_ACT_NONE;
}

/** @brief ZERO and SETUP from now on, for NB_BTN_MS.  @param s the state
 *  @param now the clock */
static void btns_show(nb_t *s, uint32_t now)
{
    s->btn_on = true;
    s->btn_until = now + NB_BTN_MS;
}

bool nb_touch(nb_t *s, bool down, bool covered, uint32_t now_ms)
{
    if (s == NULL) {
        return false;
    }
    const bool edge = down && !s->t_down;
    const bool lift = !down && s->t_down;   /* the touch's last moment */
    s->t_down = down;
    if (covered || s->scr != NB_HOME || s->role != RCNODE_ROLE_ANGLE) {
        s->holding = false;
        s->eat = false;
        if (down || lift) {
            btns_show(s, now_ms);   /* home shows them 5s after it */
        }
        return false;
    }
    if (s->btn_on) {
        if (down || lift) {
            s->btn_until = now_ms + NB_BTN_MS;
        } else if ((int32_t)(now_ms - s->btn_until) >= 0) {
            s->btn_on = false;
        }
    } else if (edge && s->geo == NUI_GEO_ROUND) {
        btns_show(s, now_ms);
        s->eat = true;
    } else if (edge) {
        s->holding = true;
        s->hold_t0 = now_ms;
        s->eat = true;
    }
    if (s->holding) {
        if (!down) {
            s->holding = false;   /* let go early: nothing shows */
        } else if (now_ms - s->hold_t0 >= NB_HOLD_MS) {
            s->holding = false;
            btns_show(s, now_ms);
        }
    }
    const bool eat = s->eat;
    if (!down) {
        s->eat = false;
    }
    return eat;
}

bool nb_btns_shown(const nb_t *s, uint32_t now_ms)
{
    return s != NULL && s->btn_on
           && ((int32_t)(now_ms - s->btn_until) < 0 || s->t_down);
}

uint16_t nb_hold_pm(const nb_t *s, uint32_t now_ms)
{
    if (s == NULL || !s->holding) {
        return 0u;
    }
    const uint32_t t = now_ms - s->hold_t0;
    return (uint16_t)(t >= NB_HOLD_MS ? 1000u : t * 1000u / NB_HOLD_MS);
}

bool nb_dirty(const nb_t *s)
{
    uint8_t rows[NRF_ROW_N];
    return s != NULL && (s->role_edit != s->role || nb_changed(s, rows) > 0u);
}

/** @brief Open SETUP's hub with a copy of the values in force.
 *  @param s the state */
static void open_setup(nb_t *s)
{
    s->edit = s->vals;
    s->aedit = s->aset;
    s->role_edit = s->role;
    s->scr = NB_HUB;
}

/** @brief SAVE: the copy goes in force.  @param s the state @param now the
 *  clock @return NRF_ACT_SAVE */
static nrf_act_t save(nb_t *s, uint32_t now)
{
    s->vals = s->edit;
    s->aset = s->aedit;
    notice(s, NB_N_SAVED, now);
    return NRF_ACT_SAVE;
}

/** @brief CALIBRATE from its first step.  @param s the state
 *  @return NRF_ACT_CAL */
static nrf_act_t cal_start(nb_t *s)
{
    memset(&s->cal, 0, sizeof s->cal);
    s->cal.turn = turn_set(s);   /* held until CALIBRATE ends */
    s->scr = NB_CAL;
    return NRF_ACT_CAL;
}

/** @brief A tap on home, MAX/MIN or the boot screen.  @param s the state
 *  @param act the action @param off it takes no tap @param now the clock
 *  @param linked a panel is linked @return what the caller does */
static nrf_act_t tap_home(nb_t *s, uint16_t act, bool off, uint32_t now,
                          bool linked)
{
    switch (act) {
    case NB_A_SETUP:
        if (off || linked) {
            notice(s, NB_N_SETUP_PANEL, now);
        } else {
            open_setup(s);
        }
        return NRF_ACT_NONE;
    case NB_A_PEAKS:
        s->scr = NB_PEAKS;
        return NRF_ACT_NONE;
    case NB_A_ZERO:
        return s->role == RCNODE_ROLE_ANGLE ? NRF_ACT_ZERO : NRF_ACT_NONE;
    case NB_A_RESET:
        return s->scr == NB_PEAKS ? NRF_ACT_RESET : NRF_ACT_NONE;
    case NB_A_BACK:
        s->scr = home_of(s);
        return NRF_ACT_NONE;
    default:
        return NRF_ACT_NONE;
    }
}

/** @brief A tap on the hub.  @param s the state @param act the action
 *  @param now the clock @return what the caller does */
static nrf_act_t tap_hub(nb_t *s, uint16_t act, uint32_t now)
{
    if (act == NB_A_BACK) {
        if (nb_dirty(s)) {
            s->scr = NB_LEAVE;
            return NRF_ACT_NONE;
        }
        s->scr = home_of(s);
        return NRF_ACT_LEAVE;
    }
    if (act == NB_A_SAVE) {
        return nb_dirty(s) ? save(s, now) : NRF_ACT_NONE;
    }
    if (act < NB_A_TILE || act >= NB_A_TILE + NB_T_N) {
        return NRF_ACT_NONE;
    }
    const uint8_t tile = (uint8_t)(act - NB_A_TILE);
    if (tile == NB_T_SCAN) {
        s->scr = NB_SCAN;
        s->stop = 0u;
        return NRF_ACT_SCAN;
    }
    if (tile == NB_T_CAL) {
        return cal_start(s);
    }
    s->tile = tile;
    s->top = 0u;
    s->scr = NB_LIST;
    return NRF_ACT_NONE;
}

/** @brief A tap on a category's list.  @param s the state @param act the
 *  action @param now the clock @return what the caller does */
static nrf_act_t tap_list(nb_t *s, uint16_t act, uint32_t now)
{
    if (act == NB_A_BACK) {
        s->scr = NB_HUB;
        return NRF_ACT_NONE;
    }
    if (act == NB_A_SAVE) {
        return nb_dirty(s) ? save(s, now) : NRF_ACT_NONE;
    }
    uint8_t rows[NB_ROWS];
    const unsigned n = nb_tile_rows(s, s->tile, rows);
    if (act < NB_A_ROW || act >= NB_A_ROW + n) {
        return NRF_ACT_NONE;
    }
    s->row = rows[act - NB_A_ROW];
    s->bad = false;
    s->buf[0] = '\0';
    switch (nb_row_kind(s->row)) {
    case NB_RK_KEYS:
        memcpy(s->buf, s->edit.name, sizeof s->buf);
        s->kpage = 0u;
        s->cur = (uint8_t)strlen(s->buf);
        s->cur = s->cur >= RCNODE_UNAME_MAX ? (uint8_t)(RCNODE_UNAME_MAX - 1u)
                                            : s->cur;
        s->scr = NB_KEYS;
        break;
    case NB_RK_PAD:
        /* The C6-1.47 steps the value in force; the round glass types a
         * new one. */
        if (s->geo != NUI_GEO_ROUND) {
            snprintf(s->buf, sizeof s->buf, "%u",
                     s->row == NRF_ROW_SHUNT ? (unsigned)s->edit.shunt
                                             : (unsigned)s->aedit.len_mm);
        }
        s->scr = NB_PAD;
        break;
    default: {
        const unsigned now_i = nb_opt_now(s, s->row);
        const unsigned fit = nui_rows_fit(nui_frame(s->geo),
                                          nui_frame(s->geo)->body_y,
                                          nui_frame(s->geo)->body_y2);
        s->ptop = (uint8_t)(fit > 0u && now_i >= fit ? now_i + 1u - fit : 0u);
        s->scr = NB_PICK;
        break;
    }
    }
    return NRF_ACT_NONE;
}

/** @brief A key on the keypad or the keyboard.  @param s the state
 *  @param act the action */
static void tap_typing(nb_t *s, uint16_t act)
{
    const size_t len = strlen(s->buf);
    const size_t max = s->scr == NB_PAD ? NB_PAD_DIGITS : RCNODE_UNAME_MAX;
    s->bad = false;
    if (act >= NB_A_CHAR && act < NB_A_CHAR + 0x80u) {
        if (len < max) {
            s->buf[len] = (char)(act - NB_A_CHAR);
            s->buf[len + 1u] = '\0';
        }
    } else if (act == NB_A_DEL) {
        if (len > 0u) {
            s->buf[len - 1u] = '\0';
        }
    } else if (act == NB_A_CLR) {
        s->buf[0] = '\0';
    } else if (act == NB_A_MINUS || act == NB_A_PLUS) {
        const int n = act == NB_A_PLUS ? 1 : -1;
        if (s->scr == NB_PAD) {
            nb_pad_step(s, n);
        } else {
            nb_name_step(s, n);
        }
    } else if (act == NB_A_LEFT) {
        s->cur = s->cur > 0u ? (uint8_t)(s->cur - 1u) : 0u;
    } else if (act == NB_A_RIGHT) {
        /* Up to one past the name, where + and - start a character. */
        if (s->cur < len && s->cur + 1u < RCNODE_UNAME_MAX) {
            s->cur = (uint8_t)(s->cur + 1u);
        }
    } else if (act == NB_A_PAGE) {
        s->kpage = (uint8_t)((s->kpage + 1u) % NB_KPAGES);
    } else if (act == NB_A_OK) {
        const bool ok = s->scr == NB_PAD ? nb_pad_take(s) : nb_name_take(s);
        if (ok) {
            s->scr = NB_LIST;
        } else {
            s->bad = true;
        }
    } else if (act == NB_A_CANCEL) {
        s->scr = NB_LIST;
    }
}

/** @brief A tap on CALIBRATE.  @param s the state @param act the action
 *  @return what the caller does */
static nrf_act_t tap_cal(nb_t *s, uint16_t act)
{
    switch (act) {
    case NB_A_BACK:
        s->scr = NB_HUB;
        return s->cal.done ? NRF_ACT_NONE : NRF_ACT_CAL_END;
    case NB_A_DONE:
        s->scr = NB_HUB;
        return NRF_ACT_NONE;
    case NB_A_AGAIN:
        return cal_start(s);
    case NB_A_NEXT:
        if (s->cal.done || !s->cal.taken) {
            return NRF_ACT_NONE;
        }
        if (s->cal.step + 1u >= NAF_CAL_STEPS) {
            return NRF_ACT_CAL_SOLVE;
        }
        ++s->cal.step;
        s->cal.taken = false;
        return NRF_ACT_CAL;
    case NB_A_PREV:
        if (s->cal.done || s->cal.step == 0u) {
            return NRF_ACT_NONE;
        }
        --s->cal.step;
        s->cal.taken = false;
        return NRF_ACT_CAL;
    default:
        return NRF_ACT_NONE;
    }
}

/** @brief A tap on UNSAVED CHANGES.  @param s the state @param act the
 *  action @param now the clock @return what the caller does */
static nrf_act_t tap_leave(nb_t *s, uint16_t act, uint32_t now)
{
    switch (act) {
    case NB_A_STAY:
    case NB_A_BACK:
        s->scr = NB_HUB;
        return NRF_ACT_NONE;
    case NB_A_DISCARD:
        s->scr = home_of(s);
        return NRF_ACT_LEAVE;
    case NB_A_SAVE:
        s->scr = home_of(s);
        return save(s, now);
    default:
        return NRF_ACT_NONE;
    }
}

nrf_act_t nb_tap(nb_t *s, uint16_t act, bool off, uint32_t now_ms,
                 bool linked)
{
    if (s == NULL || act == 0u) {
        return NRF_ACT_NONE;
    }
    s->t_input = now_ms;
    if (off && s->scr >= NB_HUB) {
        return NRF_ACT_NONE;
    }
    switch (s->scr) {
    case NB_BOOT:
    case NB_HOME:
    case NB_PEAKS:
        return tap_home(s, act, off, now_ms, linked);
    case NB_HUB:
        return tap_hub(s, act, now_ms);
    case NB_LIST:
        return tap_list(s, act, now_ms);
    case NB_PICK:
        if (act >= NB_A_OPT && act < NB_A_OPT + nb_opts(s, s->row)) {
            nb_opt_take(s, s->row, act - NB_A_OPT);
            s->scr = NB_LIST;
        } else if (act == NB_A_CANCEL || act == NB_A_BACK) {
            s->scr = NB_LIST;
        }
        return NRF_ACT_NONE;
    case NB_PAD:
    case NB_KEYS:
        tap_typing(s, act);
        return NRF_ACT_NONE;
    case NB_SCAN:
        if (act == NB_A_BACK) {
            s->scr = NB_HUB;
            return NRF_ACT_NONE;
        }
        return act == NB_A_AGAIN ? NRF_ACT_SCAN : NRF_ACT_NONE;
    case NB_CAL:
        return tap_cal(s, act);
    case NB_LEAVE:
        return tap_leave(s, act, now_ms);
    default:
        return NRF_ACT_NONE;
    }
}

/**
 * @brief A first row moved by rows and clamped to the rows a list shows.
 * @param top   the first row
 * @param rows  rows moved
 * @param n     the list's rows
 * @param shown the rows it shows
 * @return the first row
 */
static uint8_t moved(uint8_t top, int32_t rows, unsigned n, unsigned shown)
{
    const int32_t max = n > shown ? (int32_t)(n - shown) : 0;
    int32_t t = (int32_t)top + rows;
    t = t < 0 ? 0 : t > max ? max : t;
    return (uint8_t)t;
}

void nb_scroll(nb_t *s, int32_t rows, uint32_t now_ms)
{
    if (s == NULL || rows == 0) {
        return;
    }
    s->t_input = now_ms;
    const nui_frame_t *f = nui_frame(s->geo);
    const unsigned fit = nui_rows_fit(f, f->body_y, f->body_y2);
    uint8_t r[NB_ROWS];
    switch (s->scr) {
    case NB_LIST:
        s->top = moved(s->top, rows, nb_tile_rows(s, s->tile, r), fit);
        break;
    case NB_PICK:
        s->ptop = moved(s->ptop, rows, nb_opts(s, s->row), fit);
        break;
    case NB_SCAN:
        s->stop = moved(s->stop, rows, s->scan.n, fit);
        break;
    default:
        break;
    }
}

void nb_scan_done(nb_t *s, const nscan_t *r)
{
    if (s != NULL && r != NULL) {
        s->scan = *r;
        s->stop = 0u;
    }
}

void nb_zero_done(nb_t *s, naf_zero_t res, uint32_t now_ms)
{
    if (s == NULL) {
        return;
    }
    notice(s, res == NAF_ZERO_TAKEN ? NB_N_ZERO_SET
              : res == NAF_ZERO_LINKED ? NB_N_ZERO_PANEL
              : res == NAF_ZERO_WARMING ? NB_N_ZERO_WARM : NB_N_ZERO_NONE,
           now_ms);
}

void nb_cal_taken(nb_t *s, bool taken)
{
    if (s != NULL && s->scr == NB_CAL && !s->cal.done) {
        s->cal.taken = taken;
    }
}

void nb_cal_done(nb_t *s, bool ok, const uint16_t g_mg[NAF_CAL_STEPS],
                 bool saved)
{
    if (s == NULL || s->scr != NB_CAL) {
        return;
    }
    s->cal.done = true;
    s->cal.ok = ok;
    s->cal.saved = ok && saved;
    if (g_mg != NULL) {
        memcpy(s->cal.g_mg, g_mg, sizeof s->cal.g_mg);
    }
}

void nb_cal_abort(nb_t *s)
{
    if (s != NULL && s->scr == NB_CAL) {
        s->scr = NB_HUB;
    }
}

void nb_title(const nb_t *s, const nb_live_t *l, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return;
    }
    buf[0] = '\0';
    if (s == NULL || l == NULL) {
        return;
    }
    const char *word = nb_role_word(l->lang, s->role);
    const size_t k = l->ble_name != NULL ? strlen(l->ble_name) : 0u;
    if (s->vals.name[0] != '\0') {
        snprintf(buf, n, "%s", s->vals.name);
    } else if (k >= 4u) {
        snprintf(buf, n, "%s-%s", word, l->ble_name + k - 4u);
    } else {
        snprintf(buf, n, "%s", word);
    }
}
