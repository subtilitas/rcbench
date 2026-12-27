/**
 * @file
 * @brief The frame of an ESC session's screen: its stages, its hold page and
 *        editors, and its presses, one at a time: a tap acts on its release,
 *        ABORT on the press.  See esc_frame_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "esc_abort_int.h"
#include "esc_frame_int.h"
#include "esc_wire_node.h"
#include "link_pages_esc.h"
#include "link_pages_yge.h"
#include "page_req.h"
#include "port_name.h"

_Static_assert((int)LINK_ESC_BY_HAND == (int)LINK_YGE_BY_HAND, "one number for BY HAND");

/* ------------------------------------------------------------------ stages */

esc_stage_t ef_stage_of(const ef_page_t *p)
{
    const bool stood = (p->flags & (PAGE_REQ_F_STOPPED | PAGE_REQ_F_FAULT)) != 0u;

    if (!p->known || p->state == (uint8_t)PAGE_REQ_ST_FREE) {
        return p->busy ? ESC_STAGE_ENTERING : ESC_STAGE_CONNECT;
    }
    if (p->state == p->not_back) {
        return ESC_STAGE_NOT_BACK;
    }
    if (!p->ours && !p->busy) {
        return ESC_STAGE_OTHER;
    }
    switch (p->state) {
    case PAGE_REQ_ST_HAND_WAIT:
        return ESC_STAGE_HAND;
    case PAGE_REQ_ST_READY:
        if (p->busy) {
            return p->have ? ESC_STAGE_RUNNING : ESC_STAGE_ENTERING;
        }
        /* Not before the copy of this read is here: an edit would be lost to
         * it. */
        return p->have && !p->here ? ESC_STAGE_RUNNING : ESC_STAGE_SESSION;
    case PAGE_REQ_ST_RUN:
        return p->have ? ESC_STAGE_RUNNING : ESC_STAGE_ENTERING;
    case PAGE_REQ_ST_OPEN:
        if (p->busy) {
            return ESC_STAGE_ENTERING;
        }
        return stood ? ESC_STAGE_STOPPED : ESC_STAGE_PIN_HELD;
    default:
        return ESC_STAGE_ENTERING;
    }
}

bool ef_stage_aborts(esc_stage_t st)
{
    return st == ESC_STAGE_ENTERING || st == ESC_STAGE_HAND || st == ESC_STAGE_RUNNING;
}

ef_act_t ef_action_of(esc_stage_t st, bool stopped, int i)
{
    switch (st) {
    case ESC_STAGE_HAND:
        return i == 1 ? EF_ACT_HAND_DONE : EF_ACT_NONE;
    case ESC_STAGE_STOPPED:
        return i == 1 ? EF_ACT_CLOSE
               : i == 0 && !stopped ? EF_ACT_CLEAR : EF_ACT_NONE;
    case ESC_STAGE_OTHER:
        return i == 0 ? EF_ACT_RELEASE : EF_ACT_NONE;
    case ESC_STAGE_NOT_BACK:
        return i == 0 ? EF_ACT_CLOSE : EF_ACT_NONE;
    case ESC_STAGE_PIN_HELD:
        return i == 2 ? EF_ACT_CLOSE : EF_ACT_NONE;
    default:
        return EF_ACT_NONE;
    }
}

bool ef_stage_follow(esc_frame_t *t, esc_stage_t now, bool link_up)
{
    const bool over = now != t->stage_seen || (t->link_seen && !link_up);

    t->stage_seen = now;
    t->link_seen = link_up;
    if (over) {
        ef_cancel(t);
        ef_editors_close(t);
        t->page = EF_PAGE_NONE;
    }
    return over;
}

void ef_held_follow(esc_frame_t *t, bool free, bool stood, bool off_held)
{
    if (free) {
        t->no_again = false;
        t->held_stop = false;
    } else if (stood) {
        t->no_again = true;
        t->held_stop = true;
    } else if (off_held) {
        t->no_again = true;
    }
}

void ef_supply_follow(esc_frame_t *t)
{
    if (t->supply_typed) {
        return;
    }
    uint16_t mv = t->mv;
    uint16_t ma = t->ma;

    esc_wire_node_untyped(t->yge, &mv, &ma);
    if ((mv != t->mv || ma != t->ma) && t->hold_down && t->page == EF_PAGE_NONE) {
        ef_cancel(t);
    }
    t->mv = mv;
    t->ma = ma;
}

void ef_shows(esc_frame_t *t, const uint32_t *v, size_t n)
{
    uint32_t h = 2166136261u;

    for (size_t i = 0u; i < n; ++i) {
        h = (h ^ v[i]) * 16777619u;
    }
    if (h != t->sig) {
        t->sig = h;
        ++t->rev;
    }
}

/* --------------------------------------------------------- page and editors */

void ef_init(esc_frame_t *t, gfx_rect_t area, bool yge)
{
    t->area = area;
    t->yge = yge;
    t->page = EF_PAGE_NONE;
}

void ef_open(esc_frame_t *t)
{
    t->open = true;
    t->note[0] = '\0';
    ++t->rev;
}

void ef_leave(esc_frame_t *t, bool holds)
{
    ef_cancel(t);
    ef_editors_close(t);
    t->page = EF_PAGE_NONE;
    t->open = holds;
    ++t->rev;
}

void ef_note(esc_frame_t *t, const char *s, bool warn)
{
    snprintf(t->note, sizeof(t->note), "%s", s);
    t->note_warn = warn;
    ++t->rev;
}

void ef_editors_close(esc_frame_t *t)
{
    ui_keypad_close(&t->kp);
    t->kp_what = EF_KP_NONE;
    t->ch_what = EF_CH_NONE;
    t->ch_count = 0;
    ++t->rev;
}

/**
 * @brief Whether the keypad or the choice list is open.
 * @param t The frame.
 * @return true when the keypad or the choice list is open.
 */
static bool editing(const esc_frame_t *t)
{
    return t->kp.open || t->ch_what != EF_CH_NONE;
}

bool ef_covered(const esc_frame_t *t)
{
    return t->page != EF_PAGE_NONE || editing(t);
}

void ef_choice_add(esc_frame_t *t, const char *label, int value)
{
    if (t->ch_count < EF_CHOICE_MAX) {
        t->ch_values[t->ch_count] = value;
        snprintf(t->ch_labels[t->ch_count], sizeof(t->ch_labels[0]), "%s", label);
        ++t->ch_count;
    }
}

void ef_node_choices(esc_frame_t *t)
{
    const uint16_t pins = esc_wire_node_offered(t->yge);

    for (unsigned k = 1u; k <= 9u; ++k) {
        if ((pins & (1u << (k - 1u))) != 0u) {
            char name[32] = "";

            ef_choice_add(t, esc_wire_node_name(k, name, sizeof(name)),
                          ESC_WIRE_NODE_CHOICE + (int)k);
        }
    }
}

void ef_page_open(esc_frame_t *t, int kind)
{
    ef_editors_close(t);
    t->page = kind;
    t->page_lines = 0;
    memset(t->line_warn, 0, sizeof(t->line_warn));
    t->line_warn[0] = t->yge;           /* its pages open with their warning */
    t->note[0] = '\0';
}

void ef_page_add(esc_frame_t *t, const char *s)
{
    if (t->page_lines < EF_PAGE_LINES) {
        snprintf(t->lines[t->page_lines], sizeof(t->lines[0]), "%s", s);
        ++t->page_lines;
    }
}

void ef_ask_release(esc_frame_t *t, const char *pin)
{
    char line[EF_LINE];

    ef_page_open(t, EF_PAGE_RELEASE);
    ef_page_add(t, TR(EW_RELEASE_1));
    snprintf(line, sizeof(line), TR(EW_RELEASE_PIN), pin);
    ef_page_add(t, line);
    ef_page_add(t, TR(EW_RELEASE_2));
}

void ef_supply_text(const esc_frame_t *t, int what, char *out, size_t size)
{
    const bool hand = t->power == (uint8_t)LINK_ESC_BY_HAND;

    if (what == EF_KP_NONE) {
        snprintf(out, size, "%s", hand ? TR(EW_POWER_HAND) : TR(EW_POWER_SWITCHED));
    } else if (hand) {
        snprintf(out, size, "%s", TR(EW_POWER_NONE));
    } else {
        const unsigned m = what == EF_KP_VOLT ? t->mv : t->ma;

        snprintf(out, size, what == EF_KP_VOLT ? "%u.%02uV" : "%u.%02uA", m / 1000u,
                 m % 1000u / 10u);
    }
}

/* ----------------------------------------------------------------- presses */

/**
 * @brief The press ended.
 * @param t The frame.
 */
static void let_go(esc_frame_t *t)
{
    t->have = false;
    t->pressed = EF_P_NONE;
}

bool ef_safe_at(const esc_frame_t *t, esc_stage_t st, int x, int y)
{
    return esc_abort_at(t->open, ef_stage_aborts(st), ef_action_rect(t, 0), x, y);
}

void ef_press(esc_frame_t *t, const touch_event_t *evt, int what, int i, gfx_rect_t r)
{
    t->have = true;
    t->id = evt->point.id;
    t->pressed = what;
    t->which = i;
    switch (what) {
    case EF_P_KEYPAD:
        ++t->rev;
        (void)ui_keypad_event(&t->kp, evt, NULL);
        break;
    case EF_P_TAB:
        ++t->rev;
        (void)ui_tabs_event(&t->tabs, evt);
        break;
    default:
        /* Only the button changes, in the pressed colour: the rest stands. */
        t->touched = r;
        ++t->hold_rev;
        break;
    }
}

void ef_hold_begin(esc_frame_t *t, ui_text_id_t hint)
{
    t->hold_down = true;
    ui_hold_begin(&t->hold, hint);
}

bool ef_editor_at(const esc_frame_t *t, int x, int y, int *what, int *i)
{
    *what = EF_P_NONE;
    *i = -1;
    if (t->kp.open) {
        *what = EF_P_KEYPAD;
        return true;
    }
    if (t->ch_what == EF_CH_NONE) {
        return false;
    }
    for (int k = 0; k < t->ch_count; ++k) {
        if (gfx_rect_contains(ef_choice_rect(t, k), x, y)) {
            *what = EF_P_CHOICE;
            *i = k;
            return true;
        }
    }
    if (gfx_rect_contains(ef_cancel_rect(t), x, y)) {
        *what = EF_P_CHOICE_CANCEL;
    }
    return true;
}

bool ef_tab_at(const esc_frame_t *t, int x, int y)
{
    for (int i = 0; i < t->tabs.count; ++i) {
        if (gfx_rect_contains(t->tabs.rect[i], x, y)) {
            return true;
        }
    }
    return false;
}

/**
 * @brief The rest of a press on the 2s hold: a finger that leaves the button
 *        abandons it.
 * @param t   The frame.
 * @param evt The event.
 * @param r   The hold's button.
 */
static void rest_hold(esc_frame_t *t, const touch_event_t *evt, gfx_rect_t r)
{
    if (evt->type == TOUCH_EVENT_UP) {
        (void)ui_hold_end(&t->hold, evt, r);
        t->hold_down = false;
        let_go(t);
    } else if (!gfx_rect_contains(r, evt->point.x, evt->point.y)
               && ui_hold_leave(&t->hold)) {
        t->hold_down = false;
        let_go(t);
        ++t->rev;
    }
}

/**
 * @brief A release on the button the press took.
 * @param t The frame.
 * @return What is left to do.
 */
static ef_did_t tap(esc_frame_t *t)
{
    t->tapped = t->pressed;
    let_go(t);
    switch (t->tapped) {
    case EF_P_CANCEL:
        t->page = EF_PAGE_NONE;
        return EF_DID_ALL;
    case EF_P_CHOICE_CANCEL:
        ef_editors_close(t);
        return EF_DID_ALL;
    default:
        return EF_DID_TAP;
    }
}

/**
 * @brief The rest of the press taken.
 * @param t    The frame.
 * @param evt  The event.
 * @param hold The hold's button.
 * @param v    Takes the keypad's number.
 * @return What is left to do.
 */
static ef_did_t rest(esc_frame_t *t, const touch_event_t *evt, gfx_rect_t hold, float *v)
{
    const bool up = evt->type == TOUCH_EVENT_UP;

    switch (t->pressed) {
    case EF_P_KEYPAD: {
        const ui_keypad_result_t r = ui_keypad_event(&t->kp, evt, v);

        if (up) {
            let_go(t);
        }
        if (r == UI_KEYPAD_CANCEL) {
            ef_editors_close(t);
        }
        return r == UI_KEYPAD_OK ? EF_DID_NUMBER : EF_DID_ALL;
    }
    case EF_P_TAB:
        (void)ui_tabs_event(&t->tabs, evt);
        if (up) {
            t->note[0] = '\0';
            let_go(t);
        }
        return EF_DID_ALL;
    case EF_P_HOLD:
        rest_hold(t, evt, hold);
        return EF_DID_ALL;
    default:
        /* A press cut by the band or another finger ends here and does
         * nothing. */
        if (touch_event_is_tap_up(evt)
            && gfx_rect_contains(t->touched, evt->point.x, evt->point.y)) {
            return tap(t);
        }
        if (up) {
            let_go(t);
        }
        return EF_DID_ALL;
    }
}

ef_did_t ef_event(esc_frame_t *t, const touch_event_t *evt, esc_stage_t st,
                  gfx_rect_t hold, float *v)
{
    const bool down = evt->type == TOUCH_EVENT_DOWN;

    /* ABORT on the press, whatever another finger holds: a stop waits for no
     * one.  Every other press ends with it: POWER IS ON under another finger
     * would go out on its release, after the ABORT or in its place.  So does
     * what is open. */
    if (down && ef_safe_at(t, st, evt->point.x, evt->point.y)) {
        ef_cancel(t);
        ef_editors_close(t);
        t->page = EF_PAGE_NONE;
        return EF_DID_ABORT;
    }
    if (down) {
        return t->have ? EF_DID_ALL : EF_DID_DOWN;
    }
    if (!t->have || evt->point.id != t->id) {
        return EF_DID_ALL;
    }
    /* A move changes nothing shown; what a release does can change anything. */
    if (evt->type == TOUCH_EVENT_UP) {
        ++t->rev;
    }
    return rest(t, evt, hold, v);
}

bool ef_tick(esc_frame_t *t, float dt_s, const char *why)
{
    bool full = false;

    if (t->ch_what == EF_CH_TARGET && port_name_moved(&t->port_names)) {
        ef_editors_close(t);    /* its labels name other ports now */
    }
    if (t->hold_down) {
        if (why != NULL) {
            ef_cancel(t);               /* a reason came under the finger */
            ef_note(t, why, true);
        } else {
            full = ui_hold_tick(&t->hold, dt_s);
        }
        ++t->hold_rev;
    }
    if (ui_hold_flashing(&t->hold)) {
        ui_hold_flash_step(&t->hold, dt_s);
        ++t->hold_rev;
        if (!ui_hold_flashing(&t->hold)) {
            ++t->rev;           /* the page under the flash, whole */
        }
    }
    return full;
}

void ef_cancel(esc_frame_t *t)
{
    ui_keypad_cancel_press(&t->kp);
    ui_tabs_cancel(&t->tabs);
    ui_hold_spend(&t->hold);            /* a flash under way runs on */
    t->hold_down = false;
    let_go(t);
    ++t->rev;
}

bool ef_back(esc_frame_t *t)
{
    if (editing(t)) {
        ef_cancel(t);
        ef_editors_close(t);
        return true;
    }
    if (t->page != EF_PAGE_NONE) {
        t->page = EF_PAGE_NONE;
        ++t->rev;
        return true;
    }
    return false;
}

void ef_back_says(esc_frame_t *t, esc_stage_t st)
{
    char line[EF_LINE];

    snprintf(line, sizeof(line), TR(EW_BACK_FIRST),
             st == ESC_STAGE_STOPPED || st == ESC_STAGE_PIN_HELD ? TR(EW_CLOSE_PIN)
             : st == ESC_STAGE_OTHER    ? TR(EW_RELEASE_BTN)
             : st == ESC_STAGE_NOT_BACK ? TR(EW_CLOSE_AGAIN)
                                        : TR(EW_ABORT));
    ef_note(t, line, true);
}
