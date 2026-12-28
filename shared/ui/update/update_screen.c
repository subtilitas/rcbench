/**
 * @file
 * @brief PANEL UPDATE, the screen that writes an uploaded or downloaded image:
 *        wifi_screen.h says what it is for and declares its interface.
 *
 * SPDX-License-Identifier: MIT
 */

#include "wifi_screen.h"
#include "wifi_screen_test.h"

#include <stdio.h>
#include <string.h>

#include "ui_cache.h"
#include "ui_text.h"
#include "ui_press.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/**
 * @brief Returns whether (@p x, @p y) is inside @p r.
 * @param r the box
 * @param x the column, in the box's coordinates
 * @param y the line, in the box's coordinates
 * @return true when the point is inside
 */
static bool in(gfx_rect_t r, int x, int y) { return gfx_rect_contains(r, x, y); }

/**
 * @var u
 * @brief PANEL UPDATE's state: the view, the press on the one button, and
 *        which frame buffers drew it.
 */
static struct {
    update_view_t v;              /**< the view shown                       */
    bool          close;          /**< CLOSE was tapped, not yet taken      */
    bool          cancel;         /**< CANCEL was tapped, not yet taken     */
    bool          go;             /**< INSTALL ANYWAY completed, not taken  */
    ui_press_t    press;          /**< the press, on a U_HIT_*              */
    ui_cache_t    drawn;          /**< the picture                          */
    ui_hold_t     hold;           /**< INSTALL ANYWAY's 2s hold             */
} u;

/*
 * PANEL UPDATE on the whole panel:
 * A 64px title bar; the bytes in U_FONT_HEAD (20 x 36) over a bar 36px
 * tall, 976px wide; from U_LINES_Y the step or the verdict in U_FONT_HEAD
 * and the lines under it in U_FONT_BODY (12 x 24), 28px apart; the one
 * button 240 x 56px at the bottom left, 18px above the panel's edge.
 */
/** @brief The title, the bytes and the step: 20 x 36. */
#define U_FONT_HEAD  (&gfx_font_20x36)
/** @brief The lines under them: 12 x 24. */
#define U_FONT_BODY  UI_FONT_BODY
/** @brief The button: 10 x 20. */
#define U_FONT_LABEL (&gfx_font_10x20)
/** @brief The title bar's height, px. */
#define U_BAR_H      64
/** @brief The column's left edge. */
#define U_X          24
#define U_W          (UI_PANEL_W - 2 * U_X)  /**< 976px: 48 cells of
                                                  U_FONT_HEAD, 81 of BODY */
/** @brief The bytes' top. */
#define U_BYTES_Y    88
/** @brief The bar, 36px tall. */
#define U_PBAR       gfx_rect_make(U_X, 140, U_W, 36)
/** @brief The step's or the verdict's top. */
#define U_LINES_Y    208
/** @brief A U_FONT_BODY line's pitch, px. */
#define U_PITCH      28
/** @brief CLOSE or CANCEL, at the bottom left. */
#define U_CLOSE gfx_rect_make(24, UI_PANEL_H - 18 - 56, 240, 56)
/** @brief UNSIGNED: INSTALL ANYWAY's hold, at the bottom right, 480px wide. */
#define U_HOLD  gfx_rect_make(UI_PANEL_W - 24 - 480, UI_PANEL_H - 18 - 56, \
                              480, 56)

_Static_assert(56 >= UI_TAP_MIN, "CLOSE and CANCEL are a finger tall");
_Static_assert(24 + 240 + 24 <= UI_PANEL_W - 24 - 480,
               "CANCEL and INSTALL ANYWAY overlap");

/** @brief Clears the screen's state. */
static void u_reset(void)
{
    memset(&u, 0, sizeof(u));
    ui_press_drop(&u.press);
    ui_hold_reset(&u.hold);
}

void update_screen_set(const update_view_t *v)
{
    /* As wifi_screen_set(): padding costs a repaint at most. */
    /* NOLINTNEXTLINE(bugprone-suspicious-memory-comparison) */
    if (v != NULL && memcmp(v, &u.v, sizeof(u.v)) != 0) {
        u.v = *v;
        ui_cache_forget(&u.drawn);
    }
}

void update_screen_invalidate(void) { ui_cache_forget(&u.drawn); }

bool update_screen_take_close(void)
{
    const bool was = u.close;
    u.close = false;
    return was;
}

bool update_screen_take_go(void)
{
    const bool was = u.go;
    u.go = false;
    return was;
}

void update_sig_text(fw_sig_t s, char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return;
    }
    if (fw_sig_signed(s)) {
        snprintf(out, n, "%s", TR(UPS_SIGNED));
    } else {
        snprintf(out, n, "%s. %s", TR(UPS_HEAD),
                 fw_sig_bad(s) ? TR(UPS_BAD) : TR(UPS_NONE));
    }
}

bool update_screen_take_cancel(void)
{
    const bool was = u.cancel;
    u.cancel = false;
    return was;
}

const char *update_fail_text(fw_err_t e)
{
    static const ui_text_id_t k_why[FW_ERR_COUNT] = {
        [FW_OK]            = TX_UP_WHY_OTHER,
        [FW_ERR_EMPTY]     = TX_UP_WHY_EMPTY,
        [FW_ERR_SHORT]     = TX_UP_WHY_SHORT,
        [FW_ERR_TOO_BIG]   = TX_UP_WHY_TOO_BIG,
        [FW_ERR_NOT_IMAGE] = TX_UP_WHY_NOT_IMAGE,
        [FW_ERR_CHIP]      = TX_UP_WHY_CHIP,
        [FW_ERR_NO_DESC]   = TX_UP_WHY_NO_DESC,
        [FW_ERR_PROJECT]   = TX_UP_WHY_PROJECT,
        [FW_ERR_VERSION]   = TX_UP_WHY_VERSION,
        [FW_ERR_NO_HASH]   = TX_UP_WHY_NO_HASH,
        [FW_ERR_LENGTH]    = TX_UP_WHY_LENGTH,
        [FW_ERR_HASH]      = TX_UP_WHY_HASH,
        [FW_ERR_READ]      = TX_UP_WHY_READ,
        [FW_ERR_RUNNING]   = TX_UP_WHY_RUNNING,
        [FW_ERR_MEMORY]    = TX_UP_WHY_MEMORY,
        [FW_ERR_FLASH]     = TX_UP_WHY_FLASH,
        [FW_ERR_BUSY]      = TX_UP_WHY_BUSY,
        [FW_ERR_QUIET]     = TX_UP_WHY_QUIET,
        [FW_ERR_RADIO]     = TX_UP_WHY_RADIO,
        [FW_ERR_GATE]      = TX_UP_WHY_GATE,
        [FW_ERR_DROPPED]   = TX_UP_WHY_DROPPED,
    };
    const unsigned i = (unsigned)e;
    return ui_tr(i < (unsigned)FW_ERR_COUNT ? k_why[i] : TX_UP_WHY_OTHER);
}

/** @brief What a press began on. */
enum {
    U_HIT_BUTTON = 0, /**< the button at the bottom left */
    U_HIT_HOLD,       /**< INSTALL ANYWAY                */
};

/**
 * @brief Whether the button at the bottom left is there: CLOSE after a
 *        failure, CANCEL while downloading and on an UNSIGNED image, which
 *        also has the hold.
 * @return true in these states
 */
static bool u_has_button(void)
{
    return u.v.state == UPDATE_FAILED || u.v.state == UPDATE_FETCH_FAILED
           || u.v.state == UPDATE_FETCHING || u.v.state == UPDATE_UNSIGNED;
}

/**
 * @brief Runs the screen for one frame: INSTALL ANYWAY's hold, on an
 *        UNSIGNED image only.  A hold under way when the state changes
 *        ends unfired.
 * @param dt_s The frame's time, s.
 */
static void u_tick(float dt_s)
{
    if (u.hold.down || u.hold.flash_ms > 0) {
        ui_cache_forget(&u.drawn);          /* the fill follows the hold */
    }
    ui_hold_flash_step(&u.hold, dt_s);
    if (u.v.state != UPDATE_UNSIGNED) {
        if (ui_hold_left(&u.hold) && u.press.hit == U_HIT_HOLD) {
            ui_press_drop(&u.press);
        }
        return;
    }
    if (ui_hold_tick(&u.hold, dt_s)) {
        u.go = true;
        ui_hold_reached(&u.hold);
    }
}

/**
 * @brief Takes a touch event on INSTALL ANYWAY's hold: it acts when it
 *        completes; sliding off or lifting before that ends it.
 * @param evt the event of the press that began on the hold
 */
static void u_hold_event(const touch_event_t *evt)
{
    if (evt->type == TOUCH_EVENT_MOVE) {
        if (ui_press_slid(&u.press, &u.hold, evt, U_HOLD)) {
            ui_cache_forget(&u.drawn);
        }
        return;
    }
    if (evt->type == TOUCH_EVENT_UP) {
        (void)ui_hold_end(&u.hold, evt, U_HOLD);
        ui_press_drop(&u.press);
        ui_cache_forget(&u.drawn);
    }
}

/**
 * @brief Takes a touch event: a press on the button at the bottom left, its
 *        release and its cancel, and on an UNSIGNED image the hold.
 * @param evt the event; NULL is ignored
 */
static void u_event(const touch_event_t *evt)
{
    if (evt == NULL || !u_has_button()) {
        return;
    }
    const bool on = in(U_CLOSE, evt->point.x, evt->point.y);
    const bool on_hold = u.v.state == UPDATE_UNSIGNED
                         && in(U_HOLD, evt->point.x, evt->point.y);
    if (evt->type == TOUCH_EVENT_DOWN) {
        if ((on || on_hold)
            && ui_press_down(&u.press, evt, on_hold ? U_HIT_HOLD
                                                    : U_HIT_BUTTON)) {
            if (on_hold) {
                ui_hold_begin(&u.hold, TX_HOLD_HINT_INSTALL);
            }
            ui_cache_forget(&u.drawn);
        }
        return;
    }
    if (!ui_press_mine(&u.press, evt)) {
        return;
    }
    if (u.press.hit == U_HIT_HOLD) {
        u_hold_event(evt);
        return;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return;
    }
    ui_press_drop(&u.press);
    ui_cache_forget(&u.drawn);
    if (touch_event_is_tap_up(evt) && on) {
        if (u.v.state == UPDATE_FETCHING) {
            u.cancel = true;
        } else {
            u.close = true;
        }
    }
}

/** @brief Drops the press when touch events were lost. */
static void u_cancel(void)
{
    ui_press_lost(&u.press, &u.hold, U_HIT_HOLD);
    ui_cache_forget(&u.drawn);
}

/** @brief On the way out, a press ends without acting: INSTALL ANYWAY's hold
 *         needs a finger that is on this screen. */
static void u_leave(void)
{
    ui_press_drop(&u.press);
    ui_hold_reset(&u.hold);
}

/**
 * @brief One line of @p t in @p f from (U_X, @p y), as wide as the column.
 * @param c   Canvas, the whole panel.
 * @param y   The line's top.
 * @param t   The text.
 * @param f   Its face.
 * @param col Its colour.
 */
static void u_line(gfx_canvas_t *c, int y, const char *t, const gfx_font_t *f,
                   gfx_color_t col)
{
    gfx_text_in(c, gfx_rect_make(U_X, y, U_W, gfx_text_height(f, 1)), t, f,
                col, 1, GFX_ALIGN_LEFT);
}

/**
 * @brief PANEL UPDATE, drawn whole once per framebuffer and again after
 *        every change.
 * @param c            Canvas, the whole panel.
 * @param buffer_index The framebuffer drawn into.
 */
static void u_render(gfx_canvas_t *c, int buffer_index)
{
    if (ui_cache_holds(&u.drawn, buffer_index)) {
        return;
    }
    /* The whole panel and no band: nothing on the bench runs while the
     * flash is written, so there is nothing for a STOP to stop.  The
     * download before it runs with the bench SAFE, the supply off and no
     * log run; anything else ends it. */
    gfx_clear(c, UI_BG);
    const bool fetch = (u.v.state == UPDATE_FETCHING
                        || u.v.state == UPDATE_FETCH_FAILED);
    const bool failed = (u.v.state == UPDATE_FAILED
                         || u.v.state == UPDATE_FETCH_FAILED);
    const bool unsig = (u.v.state == UPDATE_UNSIGNED);
    const gfx_color_t head = failed ? UI_DANGER_FILL
                                    : (unsig ? UI_WARN_FILL : UI_ACCENT);
    gfx_fill_rect(c, 0, 0, UI_PANEL_W, U_BAR_H, head);
    char line[160];
    snprintf(line, sizeof(line),
             fetch ? TR(UPD_DL_TITLE) : (unsig ? TR(UPS_TITLE) : TR(UP_TITLE)),
             u.v.version);
    u_line(c, (U_BAR_H - gfx_text_height(U_FONT_HEAD, 1)) / 2, line,
           U_FONT_HEAD, ui_fill_ink(head));
    const unsigned pct = (u.v.total > 0u)
        ? (unsigned)((uint64_t)u.v.written * 100u / u.v.total) : 0u;
    if (unsig) {
        snprintf(line, sizeof(line), TR(UPS_BYTES), (unsigned long)u.v.total);
        u_line(c, U_BYTES_Y, line, U_FONT_HEAD, UI_TEXT);
    } else if (!fetch || u.v.total > 0u) {
        /* A download names its bytes once the image's size is known. */
        snprintf(line, sizeof(line), TR(UP_BYTES),
                 (unsigned long)u.v.written, (unsigned long)u.v.total, pct);
        u_line(c, U_BYTES_Y, line, U_FONT_HEAD, UI_TEXT);
    }
    if (!unsig) {
        ui_bar(c, U_PBAR,
               (u.v.total > 0u) ? (float)u.v.written / (float)u.v.total
                                : 0.0f,
               -1.0f, failed ? UI_DANGER : UI_ACCENT);
    }
    /* The step or the verdict in the heading face, the lines under it
     * 48px lower and U_PITCH apart. */
    const int y = U_LINES_Y, y2 = U_LINES_Y + 48;
    if (unsig) {
        u_line(c, y, TR(UPS_HEAD), U_FONT_HEAD, UI_WARN);
        u_line(c, y2, fw_sig_bad(u.v.sig) ? TR(UPS_BAD) : TR(UPS_NONE),
               U_FONT_BODY, UI_TEXT);
        u_line(c, y2 + U_PITCH, TR(UPS_NOTE_1), U_FONT_BODY, UI_TEXT);
        u_line(c, y2 + 2 * U_PITCH, TR(UPS_NOTE_2), U_FONT_BODY,
               UI_TEXT_DIM);
        ui_button_font(c, U_CLOSE, TR(CANCEL), UI_PANEL_HI,
                       ui_press_on(&u.press, U_HIT_BUTTON), true,
                       U_FONT_LABEL);
        ui_hold_button(c, U_HOLD, TR(UPS_HOLD), UI_PANEL_HI, UI_ACCENT,
                       &u.hold, false, true, U_FONT_LABEL);
    } else if (u.v.state == UPDATE_FETCHING) {
        u_line(c, y, u.v.what, U_FONT_HEAD, UI_TEXT);
        u_line(c, y2, u.v.why, U_FONT_BODY, UI_TEXT_DIM);
        u_line(c, y2 + 2 * U_PITCH, TR(UPD_DL_NOTE_1), U_FONT_BODY,
               UI_TEXT);
        u_line(c, y2 + 3 * U_PITCH, TR(UPD_DL_NOTE_2), U_FONT_BODY,
               UI_TEXT_DIM);
        ui_button_font(c, U_CLOSE, TR(CANCEL), UI_PANEL_HI,
                       ui_press_on(&u.press, U_HIT_BUTTON), true,
                       U_FONT_LABEL);
    } else if (u.v.state == UPDATE_FETCH_FAILED) {
        u_line(c, y, TR(UPD_DL_FAILED), U_FONT_HEAD, UI_DANGER);
        int ly = y2;
        u_line(c, ly, u.v.what, U_FONT_BODY, UI_WARN);
        if (u.v.why[0] != '\0') {
            ly += U_PITCH;
            u_line(c, ly, u.v.why, U_FONT_BODY, UI_TEXT_DIM);
        }
        u_line(c, ly + U_PITCH + 12, TR(UP_FAILED_2), U_FONT_BODY,
               UI_TEXT_DIM);
        ui_button_font(c, U_CLOSE, TR(UP_CLOSE), UI_PANEL_HI,
                       ui_press_on(&u.press, U_HIT_BUTTON), true, U_FONT_LABEL);
    } else if (u.v.state == UPDATE_RESTARTING) {
        /* Nothing under it: a line longer than the 48 cells breaks onto
         * the next, 48px lower. */
        (void)ui_text_wrap(c, gfx_rect_make(U_X, y, U_W,
                                            gfx_text_height(U_FONT_HEAD, 1)),
                           48, TR(UP_RESTART), U_FONT_HEAD, UI_OK);
    } else if (failed) {
        u_line(c, y, TR(UP_FAILED), U_FONT_HEAD, UI_DANGER);
        int ly = y2;
        if (u.v.what[0] != '\0') {
            /* The reason the console line names, as FETCH_FAILED's. */
            u_line(c, ly, u.v.what, U_FONT_BODY, UI_WARN);
            ly += U_PITCH + 12;
        }
        u_line(c, ly, TR(UP_FAILED_2), U_FONT_BODY, UI_TEXT_DIM);
        ui_button_font(c, U_CLOSE, TR(UP_CLOSE), UI_PANEL_HI,
                       ui_press_on(&u.press, U_HIT_BUTTON), true, U_FONT_LABEL);
    } else {
        u_line(c, y, TR(UP_NOTE_1), U_FONT_BODY, UI_TEXT);
        u_line(c, y + U_PITCH, TR(UP_NOTE_2), U_FONT_BODY, UI_TEXT_DIM);
        u_line(c, y + 2 * U_PITCH, TR(WF_Q_NOTE_2), U_FONT_BODY,
               UI_TEXT_DIM);
        /* What the release key says, 12px under the notes. */
        update_sig_text(u.v.sig, line, sizeof(line));
        u_line(c, y + 3 * U_PITCH + 12, line, U_FONT_BODY,
               fw_sig_signed(u.v.sig) ? UI_OK : UI_WARN);
    }
    ui_cache_drew(&u.drawn, buffer_index, false);
}

/** @brief The screen's hooks for the router. */
static const ui_screen_t k_update = {
    .title  = "PANEL UPDATE",
    .reset  = u_reset,
    .enter  = NULL,
    .leave  = u_leave,
    .tick   = u_tick,
    .event  = u_event,
    .cancel = u_cancel,
    .render = u_render,
    .invalidate = update_screen_invalidate,
    .la_ok = true,
};

const ui_screen_t *update_screen(void) { return &k_update; }
