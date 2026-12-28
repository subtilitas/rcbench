/**
 * @file
 * @brief SETUP > UPDATES' wireless devices: the entry and the page of
 *        rows. See upd_dev.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "upd_dev.h"
#include "upd_dev_test.h"

#include <stdio.h>
#include <string.h>

#include "fw_version.h"
#include "ui_footer.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "upd_c6.h"
#include "upd_prn.h"
#include "upd_screen.h"

/** @brief The rows' face: UPDATES' buttons and the IOmcu section's. */
#define DEV_FONT (&gfx_font_10x20)
/** @brief A row's line that DEV_FONT draws wider than its field: two rc
 *         versions of 3-digit numbers. */
#define DEV_FONT_NARROW (&gfx_font_8x16)
/** @brief The page's note: the card's face, 12 x 24. */
#define NOTE_FONT  UI_FONT_BODY
/** @brief The note's lines, 28px apart. */
#define NOTE_PITCH 28

_Static_assert(UPD_DEV_BTN_H >= UI_TAP_MIN, "a device hold is a finger tall");
_Static_assert(UPD_DEV_HEAD_Y + 20 + 4 <= UPD_DEV_LINE_Y,
               "the heading ends over the summary line");
_Static_assert(UPD_DEV_LINE_Y + 20 + 8 <= UPD_DEV_BTN_Y,
               "the summary line ends over the button");
_Static_assert(UPD_DEV_BTN_Y + UPD_DEV_BTN_H + 8 <= UPD_C6_BTN_Y,
               "the entry ends 8px over the IOmcu's hold");
_Static_assert(UPD_DEVP_LINE_DY + 20 <= UPD_DEV_BTN_H,
               "a row's line ends beside its hold");
_Static_assert(UPD_DEVP_TEXT_X + UPD_DEVP_TEXT_W + 16 <= UPD_DEVP_HOLD_X,
               "a row's text ends 16px left of its hold");
_Static_assert(UPD_DEVP_HOLD_X + UPD_DEVP_HOLD_W <= UI_PANEL_W - UI_MARGIN,
               "the holds keep the margin");
_Static_assert(UPD_DEVP_Y0 + (UPD_DEV_COUNT - 1) * UPD_DEVP_PITCH
                   + UPD_DEV_BTN_H + 24 <= UPD_PRN_Y,
               "the last device row ends 24px over PRINTER FILES");
_Static_assert(UPD_DEVP_NOTE_Y + 2 * NOTE_PITCH + 24 <= UI_FOOTER_FLOOR,
               "three lines of the note end over the footer");

/** @brief The words of one row; its hold's are upd_dev_label()'s. */
typedef struct {
    ui_text_id_t head; /**< the heading */
    ui_text_id_t hint; /**< the hold's hint */
    ui_text_id_t hint_re; /**< its hint at the carried version */
} dev_words_t;

/** @brief Each row's words. */
static const dev_words_t k_words[UPD_DEV_COUNT] = {
    [UPD_DEV_DIAL] = {
        .head = TX_UPD_DIAL_HEAD, .hint = TX_HOLD_HINT_DIAL_UPDATE,
        .hint_re = TX_HOLD_HINT_DIAL_REINSTALL,
    },
    [UPD_DEV_PNODE] = {
        .head = TX_UPD_PNODE_HEAD, .hint = TX_HOLD_HINT_PNODE_UPDATE,
        .hint_re = TX_HOLD_HINT_PNODE_REINSTALL,
    },
    [UPD_DEV_BAL] = {
        .head = TX_UPD_BAL_HEAD, .hint = TX_HOLD_HINT_BAL_UPDATE,
        .hint_re = TX_HOLD_HINT_BAL_REINSTALL,
    },
};

/** @brief One press: the entry's, a row's or BACK's. */
typedef struct {
    bool      have;  /**< a press is on it */
    uint8_t   id;    /**< its contact */
    bool      live;  /**< it began on a live hold */
    ui_hold_t hold;  /**< a row's 2s hold */
} dev_press_t;

/** @brief One row's state. */
typedef struct {
    upd_dev_view_t v;    /**< what the row shows */
    bool           req;  /**< the hold completed, not yet taken */
    dev_press_t    p;    /**< the row's press */
} dev_state_t;

/** @brief The rows. */
static dev_state_t s_rows[UPD_DEV_COUNT];
/** @brief The page is open. */
static bool        s_shown;
/** @brief The entry's press, on UPDATES. */
static dev_press_t s_entry;
/** @brief BACK's press, on the page. */
static dev_press_t s_back;
/** @brief CANCEL UPDATE's press, on the page. */
static dev_press_t s_cancel;
/** @brief CANCEL UPDATE was tapped, not yet taken. */
static bool        s_cancel_req;

/**
 * @brief A row id in range.
 * @param id the id
 * @return it, or the first row's
 */
static upd_dev_id_t in_range(upd_dev_id_t id)
{
    return (unsigned)id < (unsigned)UPD_DEV_COUNT ? id : UPD_DEV_DIAL;
}

/**
 * @brief Whether a row's hold may run now.
 * @param r the row
 * @return true while READY or REINSTALL
 */
static bool live(const dev_state_t *r)
{
    return r->v.row == DEVUPD_ROW_READY || r->v.row == DEVUPD_ROW_REINSTALL;
}

gfx_rect_t upd_dev_rect(upd_dev_id_t id)
{
    const int y = UPD_DEVP_Y0 + (int)in_range(id) * UPD_DEVP_PITCH;
    return gfx_rect_make(UPD_DEVP_HOLD_X, y, UPD_DEVP_HOLD_W, UPD_DEV_BTN_H);
}

gfx_rect_t upd_dev_entry_rect(void)
{
    return gfx_rect_make(UPD_DEV_X, UPD_DEV_BTN_Y, UPD_DEV_W, UPD_DEV_BTN_H);
}

gfx_rect_t upd_dev_back_rect(void)
{
    return ui_footer_rect(UI_FOOTER_SETTINGS);
}

gfx_rect_t upd_dev_cancel_rect(void)
{
    return ui_footer_rect(UI_FOOTER_HOLD);
}

bool upd_dev_take_cancel(void)
{
    const bool was = s_cancel_req;
    s_cancel_req = false;
    return was;
}

/**
 * @brief The row whose update runs.
 * @return its index, or UPD_DEV_COUNT for none
 */
static unsigned running_row(void)
{
    for (unsigned i = 0; i < UPD_DEV_COUNT; ++i) {
        if (s_rows[i].v.row == DEVUPD_ROW_UPDATING) {
            return i;
        }
    }
    return UPD_DEV_COUNT;
}

bool upd_dev_running(void) { return running_row() < UPD_DEV_COUNT; }

/**
 * @brief Whether CANCEL UPDATE ends the running update now: before END.
 * @return false with no update running, or from END on
 */
static bool cancel_live(void)
{
    const unsigned i = running_row();
    return i < UPD_DEV_COUNT && s_rows[i].v.phase < DEVUPD_END;
}

/** @brief Every row's press ends unfired. */
static void drop_rows(void)
{
    for (unsigned i = 0; i < UPD_DEV_COUNT; ++i) {
        dev_state_t *r = &s_rows[i];
        if (r->p.have && r->p.live) {
            (void)ui_hold_left(&r->p.hold);
        }
        r->p.have = false;
        ui_hold_reset(&r->p.hold);
    }
}

bool upd_dev_shown(void) { return s_shown; }

/** @brief Open the page.  A repaint follows. */
static void upd_dev_open(void)
{
    upd_dev_drop();
    s_shown = true;
    upd_screen_invalidate();
}

void upd_dev_close(void)
{
    upd_dev_drop();
    if (s_shown) {
        s_shown = false;
        upd_screen_invalidate();
    }
}

void upd_dev_set(upd_dev_id_t id, const upd_dev_view_t *v)
{
    dev_state_t *r = &s_rows[in_range(id)];
    /* As upd_screen_set(): padding costs a repaint at most. */
    /* NOLINTNEXTLINE(bugprone-suspicious-memory-comparison) */
    if (v == NULL || memcmp(v, &r->v, sizeof(r->v)) == 0) {
        return;
    }
    r->v = *v;
    if (!live(r) && r->p.have && r->p.live) {
        (void)ui_hold_left(&r->p.hold);
        r->p.have = false;
    }
    upd_screen_invalidate();
}

const upd_dev_view_t *upd_dev_view(upd_dev_id_t id)
{
    return &s_rows[in_range(id)].v;
}

bool upd_dev_take(upd_dev_id_t id)
{
    dev_state_t *r = &s_rows[in_range(id)];
    const bool was = r->req;
    r->req = false;
    return was;
}

void upd_dev_fire(upd_dev_id_t id) { s_rows[in_range(id)].req = true; }

void upd_dev_fire_cancel(void) { s_cancel_req = true; }

const char *upd_dev_reason(const upd_dev_view_t *v)
{
    if (v == NULL) {
        return NULL;
    }
    switch (v->row) {
    case DEVUPD_ROW_NO_IMAGE:   return TR(DEV_WHY_NO_IMAGE);
    case DEVUPD_ROW_BAD_IMAGE:  return TR(DEV_WHY_BAD_IMAGE);
    case DEVUPD_ROW_CHECKING:   return TR(DEV_WHY_CHECKING);
    case DEVUPD_ROW_NOT_LINKED: return TR(DEV_WHY_NOT_LINKED);
    case DEVUPD_ROW_ARMED:      return TR(DEV_WHY_ARMED);
    case DEVUPD_ROW_BUSY:       return TR(DEV_WHY_BUSY);
    case DEVUPD_ROW_UPDATING:   return TR(DEV_WHY_UPDATING);
    case DEVUPD_ROW_USB:        return TR(DEV_WHY_USB);
    case DEVUPD_ROW_READY:
    case DEVUPD_ROW_REINSTALL:
    default:
        return NULL;
    }
}

/**
 * @brief A version as text, or @p none's text.
 * @param out  the text
 * @param n    bytes of @p out
 * @param have whether there is a version
 * @param v    the version
 * @param none the text for none
 */
static void ver_text(char *out, size_t n, bool have, fw_version_t v,
                     const char *none)
{
    if (have) {
        (void)fw_version_format(v, out, n);
    } else {
        snprintf(out, n, "%s", none);
    }
}

/** @brief A board's words on the power node's row; UPD_DEV_BOARD_ROW's
 *         are the row's own. */
typedef struct {
    ui_text_id_t head; /**< the row's heading */
    ui_text_id_t step; /**< UPDATES' step, and the hold's label */
    ui_text_id_t name; /**< the band's lines */
} board_words_t;

/** @brief The words of each board, by upd_dev_board_t. */
static const board_words_t k_board[UPD_DEV_BOARD_COUNT] = {
    [UPD_DEV_BOARD_ROW] = { TX_UPD_PNODE_HEAD, TX_UPD_WIZ_N_PNODE,
                            TX_DEV_NAME_PNODE },
    [UPD_DEV_BOARD_DISPLAY] = { TX_UPD_DNODE_HEAD, TX_UPD_WIZ_N_DNODE,
                                TX_DEV_NAME_DNODE },
    [UPD_DEV_BOARD_WS185] = { TX_UPD_WS185_HEAD, TX_UPD_WIZ_N_WS185,
                              TX_DEV_NAME_WS185 },
    [UPD_DEV_BOARD_WS169] = { TX_UPD_WS169_HEAD, TX_UPD_WIZ_N_WS169,
                              TX_DEV_NAME_WS169 },
    /* On the Dial's row only: a node never has it. */
    [UPD_DEV_BOARD_K518] = { TX_UPD_PNODE_HEAD, TX_UPD_WIZ_N_PNODE,
                             TX_DEV_NAME_PNODE },
};

/**
 * @brief The power node row's words for a board.
 * @param board upd_dev_board_t; out of range is UPD_DEV_BOARD_ROW
 * @return the words
 */
static const board_words_t *board_words(unsigned board)
{
    return &k_board[board < UPD_DEV_BOARD_COUNT ? board : 0u];
}

upd_dev_board_t upd_dev_board_of(unsigned img)
{
    switch (img) {
    case DEVIMG_PNODE_S3:   return UPD_DEV_BOARD_DISPLAY;
    case DEVIMG_NODE_WS185: return UPD_DEV_BOARD_WS185;
    case DEVIMG_NODE_WS169: return UPD_DEV_BOARD_WS169;
    case DEVIMG_DIAL_K518:  return UPD_DEV_BOARD_K518;
    default:                return UPD_DEV_BOARD_ROW;
    }
}

const char *upd_dev_name(upd_dev_id_t id, unsigned board)
{
    switch (in_range(id)) {
    case UPD_DEV_PNODE: return ui_tr(board_words(board)->name);
    case UPD_DEV_BAL:   return TR(DEV_NAME_BAL);
    case UPD_DEV_DIAL:
    default:            return TR(DEV_NAME_DIAL);
    }
}

const char *upd_dev_board_step(void)
{
    return ui_tr(board_words(upd_dev_view(UPD_DEV_PNODE)->board)->step);
}

const char *upd_dev_head(upd_dev_id_t id, const upd_dev_view_t *v)
{
    const upd_dev_id_t r = in_range(id);
    if (r == UPD_DEV_PNODE && v != NULL) {
        return ui_tr(board_words(v->board)->head);
    }
    return ui_tr(k_words[r].head);
}

void upd_dev_line(upd_dev_id_t id, const upd_dev_view_t *v, char *out,
                  size_t n)
{
    char run[24], car[24];
    ver_text(run, sizeof(run), v->known, v->running, TR(UPD_DEV_NOT_LINKED));
    ver_text(car, sizeof(car), v->have_image, v->carried, TR(UPD_C6_NONE));
    /* Each format is named at its call, so that
     * tools/check_formats.py holds it to its arguments.  The heading
     * names a node's board. */
    if (in_range(id) == UPD_DEV_DIAL) {
        if (v->row == DEVUPD_ROW_USB) {
            snprintf(out, n, TR(UPD_K518_USB), run);
        } else if (v->board == UPD_DEV_BOARD_K518) {
            snprintf(out, n, TR(UPD_K518_LINE), run, car);
        } else {
            snprintf(out, n, TR(UPD_DIAL_LINE), run, car);
        }
    } else {
        snprintf(out, n, TR(UPD_NODE_LINE), run, car);
    }
}

/**
 * @brief The label while the device asks for its confirmation.
 * @param id   the row
 * @param board upd_dev_board_t: the Guition JC3636K518C asks for a tap, not
 *              a press
 * @param secs the seconds the device gave
 * @param out  receives it
 * @param n    its bytes
 */
static void press_label(upd_dev_id_t id, unsigned board, unsigned secs,
                        char *out, size_t n)
{
    switch (id) {
    case UPD_DEV_PNODE:
    case UPD_DEV_BAL:
        snprintf(out, n, TR(UPD_NODE_PRESS), secs);
        break;
    case UPD_DEV_DIAL:
    default:
        if (board == UPD_DEV_BOARD_K518) {
            snprintf(out, n, TR(UPD_K518_PRESS), secs);
        } else {
            snprintf(out, n, TR(UPD_DIAL_PRESS), secs);
        }
        break;
    }
}

/**
 * @brief The Dial's hold label but for its confirmation.
 * @param v   the view
 * @param out receives it
 * @param n   its bytes
 */
static void dial_label(const upd_dev_view_t *v, char *out, size_t n)
{
    if (v->row != DEVUPD_ROW_UPDATING) {
        snprintf(out, n, "%s", v->row == DEVUPD_ROW_REINSTALL
                                   ? TR(UPD_DIAL_REINSTALL)
                                   : TR(UPD_DIAL_HOLD));
    } else if (v->phase >= DEVUPD_SEND) {
        snprintf(out, n, TR(UPD_DIAL_PROGRESS),
                 v->percent > 100u ? 100u : v->percent);
    } else {
        snprintf(out, n, "%s", TR(UPD_DIAL_CONNECTING));
    }
}

/**
 * @brief A node's hold label but for its confirmation: it names the node as
 *        the row's heading and UPDATES' step do.
 * @param id  UPD_DEV_PNODE or UPD_DEV_BAL
 * @param v   the view
 * @param out receives it
 * @param n   its bytes
 */
static void node_label(upd_dev_id_t id, const upd_dev_view_t *v, char *out,
                       size_t n)
{
    const char *name = ui_tr(id == UPD_DEV_BAL ? TX_UPD_WIZ_N_BAL
                                               : board_words(v->board)->step);
    if (v->row == DEVUPD_ROW_REINSTALL) {
        snprintf(out, n, TR(UPD_NODE_REINSTALL), name);
    } else if (v->row != DEVUPD_ROW_UPDATING) {
        snprintf(out, n, TR(UPD_NODE_HOLD), name);
    } else if (v->phase >= DEVUPD_SEND) {
        snprintf(out, n, TR(UPD_NODE_PROGRESS), name,
                 v->percent > 100u ? 100u : v->percent);
    } else {
        snprintf(out, n, TR(UPD_NODE_CONNECTING), name);
    }
}

void upd_dev_label(upd_dev_id_t id, const upd_dev_view_t *v, char *out,
                   size_t n)
{
    const upd_dev_id_t r = in_range(id);
    if (upd_fetch_label(&v->fetch, out, n)) {
        return;
    }
    if (v->row == DEVUPD_ROW_UPDATING && v->phase == DEVUPD_CONFIRM) {
        press_label(r, v->board, v->secs, out, n);
    } else if (r == UPD_DEV_DIAL) {
        dial_label(v, out, n);
    } else {
        node_label(r, v, out, n);
    }
}

void upd_dev_summary(char *out, size_t n)
{
    unsigned known = 0u, other = 0u;
    for (unsigned i = 0; i < UPD_DEV_COUNT; ++i) {
        known += s_rows[i].v.known ? 1u : 0u;
        other += s_rows[i].v.row == DEVUPD_ROW_READY ? 1u : 0u;
    }
    snprintf(out, n, TR(UPD_DEVS_LINE), known, (unsigned)UPD_DEV_COUNT,
             other);
}

void upd_dev_entry_label(char *out, size_t n)
{
    for (unsigned i = 0; i < UPD_DEV_COUNT; ++i) {
        if (s_rows[i].v.row == DEVUPD_ROW_UPDATING) {
            upd_dev_label((upd_dev_id_t)i, &s_rows[i].v, out, n);
            return;
        }
    }
    snprintf(out, n, "%s", TR(UPD_DEVS_OPEN));
}

bool upd_dev_pressed(void)
{
    if (s_entry.have || s_back.have || s_cancel.have || upd_prn_pressed()) {
        return true;
    }
    for (unsigned i = 0; i < UPD_DEV_COUNT; ++i) {
        if (s_rows[i].p.have) {
            return true;
        }
    }
    return false;
}

/**
 * @brief A touch event for a tap button: the entry or BACK.
 * @param p     its press
 * @param rect  its rectangle
 * @param evt   the event
 * @param other another control holds a press
 * @return 1 when it took the event, 2 when that was a tap on it, 0 when
 *         it did not take it
 */
static int tap_event(dev_press_t *p, gfx_rect_t rect, const touch_event_t *evt,
                     bool other)
{
    const int x = evt->point.x, y = evt->point.y;
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (other || p->have || !gfx_rect_contains(rect, x, y)) {
            return 0;
        }
        p->have = true;
        p->id = evt->point.id;
        upd_screen_invalidate();
        return 1;
    }
    if (!p->have || evt->point.id != p->id) {
        return 0;
    }
    if (evt->type == TOUCH_EVENT_MOVE) {
        if (!gfx_rect_contains(rect, x, y)) {
            p->have = false;
            upd_screen_invalidate();
        }
        return 1;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return 1;
    }
    p->have = false;
    upd_screen_invalidate();
    return touch_event_is_tap_up(evt) && gfx_rect_contains(rect, x, y) ? 2
                                                                      : 1;
}

/**
 * @brief A touch event for one row.
 * @param id    the row
 * @param evt   the event
 * @param other another control holds a press
 * @return true when the row took it
 */
static bool row_event(upd_dev_id_t id, const touch_event_t *evt, bool other)
{
    dev_state_t *r = &s_rows[id];
    const int x = evt->point.x, y = evt->point.y;
    const gfx_rect_t rect = upd_dev_rect(id);
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (other || r->p.have || !gfx_rect_contains(rect, x, y)) {
            return false;
        }
        r->p.have = true;
        r->p.id = evt->point.id;
        r->p.live = live(r);
        if (r->p.live) {
            ui_hold_begin(&r->p.hold, r->v.row == DEVUPD_ROW_REINSTALL
                                          ? k_words[id].hint_re
                                          : k_words[id].hint);
        }
        upd_screen_invalidate();
        return true;
    }
    if (!r->p.have || evt->point.id != r->p.id) {
        return false;
    }
    if (evt->type == TOUCH_EVENT_MOVE) {
        /* Sliding off abandons it, as on every held control. */
        if (!gfx_rect_contains(rect, x, y)) {
            if (r->p.live) {
                (void)ui_hold_leave(&r->p.hold);
            }
            r->p.have = false;
            upd_screen_invalidate();
        }
        return true;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return true;
    }
    r->p.have = false;
    upd_screen_invalidate();
    if (r->p.live) {
        /* The hold acts when it completes; the release only ends it. */
        (void)ui_hold_end(&r->p.hold, evt, rect);
        return true;
    }
    if (touch_event_is_tap_up(evt) && gfx_rect_contains(rect, x, y)) {
        ui_router_set_notice(upd_dev_reason(&r->v));
    }
    return true;
}

/**
 * @brief A touch event on the open page: a row's, BACK's, or nobody's.
 * @param evt the event
 */
static void page_event(const touch_event_t *evt)
{
    for (unsigned i = 0; i < UPD_DEV_COUNT; ++i) {
        const bool busy = upd_dev_pressed() && !s_rows[i].p.have;
        if (row_event((upd_dev_id_t)i, evt, busy)) {
            return;
        }
    }
    if (upd_prn_event(evt, upd_dev_pressed() && !upd_prn_pressed())) {
        return;
    }
    if (running_row() < UPD_DEV_COUNT || s_cancel.have) {
        const bool other = upd_dev_pressed() && !s_cancel.have;
        const int got = tap_event(&s_cancel, upd_dev_cancel_rect(), evt,
                                  other);
        if (got == 2) {
            if (cancel_live()) {
                s_cancel_req = true;
            } else if (running_row() < UPD_DEV_COUNT) {
                ui_router_set_notice(TR(DEV_WHY_INSTALLING));
            }
        }
        if (got != 0) {
            return;
        }
    }
    const bool busy = upd_dev_pressed() && !s_back.have;
    if (tap_event(&s_back, upd_dev_back_rect(), evt, busy) == 2) {
        upd_dev_close();
    }
}

bool upd_dev_event(const touch_event_t *evt, bool other)
{
    if (evt == NULL) {
        return false;
    }
    if (s_shown) {
        page_event(evt);
        return true;
    }
    const int got = tap_event(&s_entry, upd_dev_entry_rect(), evt, other);
    if (got == 2) {
        upd_dev_open();
    }
    return got != 0;
}

bool upd_dev_tick(float dt_s)
{
    bool moving = upd_prn_tick(dt_s);
    for (unsigned i = 0; i < UPD_DEV_COUNT; ++i) {
        dev_state_t *r = &s_rows[i];
        moving = moving || r->p.hold.down || r->p.hold.flash_ms > 0;
        ui_hold_flash_step(&r->p.hold, dt_s);
        if (r->p.have && r->p.live && live(r)
            && ui_hold_tick(&r->p.hold, dt_s)) {
            r->req = true;
            ui_hold_reached(&r->p.hold);
        }
    }
    return moving;
}

bool upd_dev_flashing(void)
{
    if (upd_prn_flashing()) {
        return true;
    }
    for (unsigned i = 0; i < UPD_DEV_COUNT; ++i) {
        if (s_rows[i].p.hold.flash_ms > 0) {
            return true;
        }
    }
    return false;
}

void upd_dev_drop(void)
{
    drop_rows();
    upd_prn_drop();
    s_entry.have = false;
    s_back.have = false;
    s_cancel.have = false;
}

void upd_dev_render(gfx_canvas_t *c)
{
    char line[96];
    const int h = gfx_text_height(DEV_FONT, 1);
    gfx_text_in(c, gfx_rect_make(UPD_DEV_X, UPD_DEV_HEAD_Y, UPD_DEV_W, h),
                TR(UPD_DEVS_HEAD), DEV_FONT, UI_TEXT_DIM, 1, GFX_ALIGN_LEFT);
    upd_dev_summary(line, sizeof(line));
    gfx_text_in(c, gfx_rect_make(UPD_DEV_X, UPD_DEV_LINE_Y, UPD_DEV_W, h),
                line, DEV_FONT, UI_TEXT, 1, GFX_ALIGN_LEFT);
    upd_dev_entry_label(line, sizeof(line));
    ui_button_font(c, upd_dev_entry_rect(), line, UI_PANEL_HI, s_entry.have,
                   true, DEV_FONT);
}

void upd_dev_render_page(gfx_canvas_t *c)
{
    char line[96];
    gfx_clear(c, UI_BG);
    const int h = gfx_text_height(DEV_FONT, 1);
    for (unsigned i = 0; i < UPD_DEV_COUNT; ++i) {
        const upd_dev_id_t id = (upd_dev_id_t)i;
        dev_state_t *r = &s_rows[i];
        const int y = UPD_DEVP_Y0 + (int)i * UPD_DEVP_PITCH;
        gfx_text_in(c, gfx_rect_make(UPD_DEVP_TEXT_X, y, UPD_DEVP_TEXT_W, h),
                    upd_dev_head(id, &r->v), DEV_FONT, UI_TEXT_DIM, 1,
                    GFX_ALIGN_LEFT);
        upd_dev_line(id, &r->v, line, sizeof(line));
        gfx_text_in(c, gfx_rect_make(UPD_DEVP_TEXT_X, y + UPD_DEVP_LINE_DY,
                                     UPD_DEVP_TEXT_W, h),
                    line,
                    ui_text_fits(DEV_FONT, line, UPD_DEVP_TEXT_W, h, 0)
                        ? DEV_FONT : DEV_FONT_NARROW,
                    UI_TEXT, 1, GFX_ALIGN_LEFT);
        upd_dev_label(id, &r->v, line, sizeof(line));
        gfx_color_t fill = UI_PANEL_HI;
        if (live(r)) {
            fill = ui_hold_button_fill(UI_PANEL_HI, UI_OK, &r->p.hold);
        }
        /* A running update's label reads bright: the device's ask. */
        ui_button_font(c, upd_dev_rect(id), line, fill, false,
                       live(r) || r->v.row == DEVUPD_ROW_UPDATING, DEV_FONT);
    }
    upd_prn_render(c);
    (void)ui_text_wrap(c, gfx_rect_make(UPD_DEVP_TEXT_X, UPD_DEVP_NOTE_Y,
                                        UI_PANEL_W - 2 * UPD_DEVP_TEXT_X,
                                        gfx_text_height(NOTE_FONT, 1)),
                       NOTE_PITCH, TR(UPD_DEVS_NOTE), NOTE_FONT,
                       UI_TEXT_DIM);
    ui_footer_name(c, ui_footer_rect(UI_FOOTER_NAME), "UPDATES", NULL, false);
    if (running_row() < UPD_DEV_COUNT) {
        ui_button_font(c, upd_dev_cancel_rect(), TR(UPD_DEVS_CANCEL),
                       UI_PANEL_HI, s_cancel.have, cancel_live(), DEV_FONT);
    }
    ui_button_font(c, upd_dev_back_rect(), TR(UPD_DEVS_BACK), UI_PANEL_HI,
                   s_back.have, true, DEV_FONT);
}
