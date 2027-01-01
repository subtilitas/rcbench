/**
 * @file
 * @brief TRAVEL USED, the linkage check after a RUDDER AUTO run: the card in
 *        READY's place, TRAVEL in RUDDER AUTO's box, and the lines RUDDER
 *        draws as well.  See servo_linkage_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "gfx_key.h"
#include "settings.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

/** @brief The card's inner column, READY's. */
#define LK_X (RCARD_X + 12)
#define LK_W (RCARD_W - 24)      /**< Its width: 356px. */
#define LK_USED_Y 96             /**< The travel used, 36px. */
#define LK_SIDE_Y 140            /**< The side at 1000us. */
#define LK_FULL_Y 190            /**< FULL TRAVEL, a key tall. */
#define LK_HEAD_Y 248            /**< The levers' heading. */
#define LK_PITCH  24             /**< Between two lines, px. */
#define LK_AGAIN_Y (LK_HEAD_Y + 3 * LK_PITCH + 2) /**< What follows. */
#define LK_KEY_Y  348            /**< READY. */
#define LK_KEY_W  160            /**< READY's and FULL TRAVEL's width, px. */

_Static_assert(LK_SIDE_Y + 2 * LK_PITCH <= LK_FULL_Y
                   && LK_FULL_Y + UI_TAP_MIN <= LK_HEAD_Y
                   && LK_AGAIN_Y + 20 <= LK_KEY_Y
                   && LK_KEY_Y + UI_TAP_MIN <= READY_RAIL_Y - 4,
               "the card's parts lie one under the other, over the rail line");

/** @brief What a finger of the card's is on. */
enum {
    LK_P_NONE = 0, /**< nothing                       */
    LK_P_CARD,     /**< the card beside its keys      */
    LK_P_FULL,     /**< FULL TRAVEL                   */
    LK_P_READY,    /**< READY                         */
    LK_P_TRAVEL,   /**< TRAVEL in RUDDER AUTO's box   */
};

/** @brief The card's state. */
typedef struct {
    bool    open;     /**< it stands in READY's place             */
    uint8_t pressed;  /**< LK_P_*                                 */
    uint8_t press_id; /**< that contact's track id                */
} lk_state_t;

/** @brief The one instance. */
static lk_state_t s_lk;

void lk_reset(void)
{
    memset(&s_lk, 0, sizeof(s_lk));
    lkr_close();
}

bool lk_now(servo_linkage_t *l)
{
    servo_rauto_linkage(svs_rauto(),
                        (uint16_t)settings_get_int(SET_RUDDER_FULL), l);
    return l->known;
}

/**
 * @brief A finger went down on a key.
 * @param at LK_P_*
 * @param id the contact's track id
 */
static void press(uint8_t at, uint8_t id)
{
    s_lk.pressed  = at;
    s_lk.press_id = id;
    ++s.ctrl_rev;
}

/** @brief Whether a run or its start is under way.  @return true while one is */
static bool busy(void)
{
    return svs_rauto_running() || svs_seq_busy();
}

bool lk_shown(void)
{
    servo_linkage_t l;
    return s_lk.open && s.fn == SERVO_FN_RAUTO && !busy() && !value_live()
           && lk_now(&l);
}

void lk_run_ended(void)
{
    servo_linkage_t l;
    s_lk.open = svs_run_cfg() == NULL && s.fn == SERVO_FN_RAUTO && lk_now(&l);
}

void lk_close(void)
{
    lk_cancel();
    if (s_lk.open) {
        s_lk.open = false;
        ++s.ctrl_rev;
    }
}

/* ------------------------------------------------------------- the lines */

/**
 * @brief A factor as it is read: "0.5x".
 * @param x10 it, 0.1
 * @param buf receives it, 8 bytes
 * @return @p buf
 */
static const char *factor(uint16_t x10, char buf[8])
{
    snprintf(buf, 8u, "%u.%ux", (unsigned)x10 / 10u % 10u,
             (unsigned)x10 % 10u);
    return buf;
}

const char *lk_word(const servo_linkage_t *l, int *ink)
{
    const bool good = l->verdict == (uint8_t)SERVO_LINKAGE_GOOD;
    if (ink != NULL) {
        *ink = good ? (int)UI_C_OK : (int)UI_C_WARN;
    }
    return good ? TR(LK_GOOD)
           : l->verdict == (uint8_t)SERVO_LINKAGE_SHORT ? TR(LK_SHORT)
                                                        : TR(LK_LITTLE);
}

/**
 * @brief A lever's line.
 * @param horn  the rudder horn; else the servo arm
 * @param l     the check
 * @param left  as lk_line()
 * @param right as lk_line()
 */
static void lever_line(bool horn, const servo_linkage_t *l, char *left,
                       char *right)
{
    const servo_linkage_lever_t *v = horn ? &l->horn : &l->arm;
    char x[8];
    if (v->x10 == 0u) {
        return;
    }
    const bool longer = horn == (l->verdict == (uint8_t)SERVO_LINKAGE_LITTLE);
    snprintf(left, LK_TEXT, horn ? TR(LK_HORN) : TR(LK_ARM),
             factor(v->x10, x), longer ? TR(LK_LONGER) : TR(LK_SHORTER));
    snprintf(right, 8u, "%u%%", (unsigned)v->then_pct % 1000u);
}

void lk_line(const servo_linkage_t *l, lk_line_t i, char *left, char *right)
{
    left[0] = '\0';
    right[0] = '\0';
    if (!l->known) {
        return;
    }
    const bool none = l->arm.x10 == 0u && l->horn.x10 == 0u;
    switch (i) {
    case LK_L_LO:
    case LK_L_HI: {
        const unsigned k = i == LK_L_HI ? 1u : 0u;
        snprintf(left, LK_TEXT, TR(LK_SIDE), k == 0u ? 1000u : 2000u,
                 (double)l->target_deg[k], (double)l->full_deg[k]);
        snprintf(right, 8u, "%u%%", (unsigned)l->side_pct[k] % 1000u);
        break;
    }
    case LK_L_HEAD:
        snprintf(left, LK_TEXT, "%s",
                 l->verdict == (uint8_t)SERVO_LINKAGE_GOOD ? TR(LK_FIT)
                 : none ? TR(LK_NONE) : TR(LK_CHANGE));
        snprintf(right, 8u, "%s", none ? "" : TR(LK_THEN));
        break;
    case LK_L_ARM:
        lever_line(l->arm.x10 == 0u, l, left, right);
        break;
    case LK_L_HORN:
        if (l->arm.x10 != 0u) {
            lever_line(true, l, left, right);
        }
        break;
    default:
        break;
    }
}

void lk_draw_used(gfx_canvas_t *c, int x, int y, const servo_linkage_t *l)
{
    char t[8];
    int ink = (int)UI_C_TEXT;
    const char *word = lk_word(l, &ink);
    snprintf(t, sizeof(t), "%u%%", (unsigned)l->used_pct % 1000u);
    const gfx_color_t col = ui_theme_color((ui_color_id_t)ink);
    gfx_text(c, x, y, t, SV_FONT_HEAD, col, 1);
    gfx_text(c, x + gfx_text_width(SV_FONT_HEAD, t, 1) + 12, y + 14, word,
             SV_FONT_LABEL, col, 1);
}

void lk_draw_line(gfx_canvas_t *c, gfx_rect_t r, const servo_linkage_t *l,
                  lk_line_t i)
{
    char left[LK_TEXT], right[8];
    lk_line(l, i, left, right);
    const gfx_color_t ink = ui_theme_color(i == LK_L_HEAD ? UI_C_TEXT_DIM
                                                          : UI_C_TEXT);
    gfx_text_in(c, r, left, SV_FONT_LABEL, ink, 1, GFX_ALIGN_LEFT);
    gfx_text_in(c, r, right, SV_FONT_LABEL, ink, 1, GFX_ALIGN_RIGHT);
}

/* -------------------------------------------------------------- the card */

gfx_rect_t lk_full_rect(void)
{
    return (gfx_rect_t){ (int16_t)(LK_X + LK_W - LK_KEY_W), LK_FULL_Y,
                         LK_KEY_W, UI_TAP_MIN };
}

gfx_rect_t lk_ready_rect(void)
{
    return (gfx_rect_t){ LK_X, LK_KEY_Y, LK_KEY_W, UI_TAP_MIN };
}

/** @brief Whether FULL TRAVEL is a number to type: a Hitec servo's travel is
 *         taken as read.
 *  @return true for a KST or Chaservo servo */
static bool full_typed(void)
{
    return svs_rauto()->cfg.family == (uint8_t)SERVO_RAUTO_FAM_KST;
}

/**
 * @brief FULL TRAVEL: the value set, or the larger one the servo was read
 *        with, which counts.
 * @param c the canvas
 * @param l the check
 */
static void draw_full(gfx_canvas_t *c, const servo_linkage_t *l)
{
    const gfx_rect_t r = lk_full_rect();
    gfx_text(c, LK_X, r.y + (r.h - 20) / 2, TR(LK_FULL), SV_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    if (!full_typed()) {
        gfx_text_in(c, r, TR(LK_AS_READ), SV_FONT_LABEL,
                    ui_theme_color(UI_C_TEXT), 1, GFX_ALIGN_RIGHT);
        return;
    }
    char t[8];
    snprintf(t, sizeof(t), "%u", (unsigned)l->full % 10000u);
    ui_button_font(c, r, t, ui_theme_color(UI_C_PANEL_SUNK),
                   s_lk.pressed == LK_P_FULL, true, SV_FONT_LABEL);
}

void lk_render(gfx_canvas_t *c)
{
    servo_linkage_t l;
    (void)lk_now(&l);
    const gfx_rect_t a = ready_card_rect();
    const gfx_rect_t old = gfx_clip_get(c);
    gfx_clip_intersect(c, (gfx_rect_t){ (int16_t)(a.x + 1), (int16_t)(a.y + 1),
                                        (int16_t)(a.w - 2),
                                        (int16_t)(a.h - 2) });
    ui_card_clear(c, a, ui_theme_color(UI_C_PANEL));
    gfx_clip_set(c, old);
    ui_panel_header(c, a, TR(LK_TITLE), ui_theme_color(UI_C_ACCENT));
    lk_draw_used(c, LK_X, LK_USED_Y, &l);
    static const int16_t k_y[LK_LINES] = {
        LK_SIDE_Y, LK_SIDE_Y + LK_PITCH, LK_HEAD_Y, LK_HEAD_Y + LK_PITCH,
        LK_HEAD_Y + 2 * LK_PITCH,
    };
    for (int i = 0; i < (int)LK_LINES; ++i) {
        lk_draw_line(c, (gfx_rect_t){ LK_X, k_y[i], LK_W, 20 }, &l,
                     (lk_line_t)i);
    }
    if (l.verdict != (uint8_t)SERVO_LINKAGE_GOOD) {
        gfx_text(c, LK_X, LK_AGAIN_Y, TR(LK_AGAIN), SV_FONT_LABEL,
                 ui_theme_color(UI_C_TEXT_DIM), 1);
    }
    draw_full(c, &l);
    ui_button_font(c, lk_ready_rect(), TR(RDY_TITLE),
                   ui_theme_color(UI_C_PANEL_HI), s_lk.pressed == LK_P_READY,
                   true, SV_FONT_LABEL);
    ready_render_rail(c);
}

uint32_t lk_sig(void)
{
    servo_linkage_t l;
    const bool have = lk_now(&l);
    const uint32_t v[] = {
        lk_shown() ? 1u : 0u, have && !busy() ? 1u : 0u, s_lk.pressed,
        l.used_pct, l.side_pct[0], l.side_pct[1], l.full,
        (uint32_t)lroundf(l.full_deg[0] * 10.0f),
        (uint32_t)lroundf(l.full_deg[1] * 10.0f), full_typed() ? 1u : 0u,
    };
    return gfx_key_words(GFX_KEY_SEED, v, sizeof(v) / sizeof(v[0]));
}

/* ------------------------------------------------- TRAVEL in the box */

gfx_rect_t lk_key_rect(void)
{
    servo_linkage_t l;
    if (!rauto_shown() || busy() || !lk_now(&l)) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    /* Right of TARGET 2000us, to 10px inside the card's right edge: GRAPH's
     * place one row higher. */
    const gfx_rect_t t = rauto_rect(RA_C_HI);
    const int x = t.x + t.w + 10;
    return (gfx_rect_t){ (int16_t)x, t.y,
                         (int16_t)(PAD + LCARD_W - 10 - x), t.h };
}

bool lk_key_down(const touch_event_t *evt)
{
    if (evt == NULL
        || !gfx_rect_contains(lk_key_rect(), evt->point.x, evt->point.y)) {
        return false;
    }
    if (!svs_press_held()) {
        press(LK_P_TRAVEL, evt->point.id);
    }
    return true;
}

void lk_key_draw(gfx_canvas_t *c)
{
    const gfx_rect_t r = lk_key_rect();
    if (r.w > 0) {
        ui_button_font(c, r, TR(LK_KEY), ui_theme_color(UI_C_PANEL_HI),
                       s_lk.pressed == LK_P_TRAVEL, true, SV_FONT_LABEL);
    }
}

/* ------------------------------------------------------------ the presses */

/** @brief FULL TRAVEL's keypad over the left column. */
static void open_full(void)
{
    const setting_def_t *d = settings_def(SET_RUDDER_FULL);
    ui_keypad_open(&s.kp, overlay_area(), TR(LK_FULL), d->unit,
                   settings_get(SET_RUDDER_FULL), d->min, d->max,
                   decimals_of(SET_RUDDER_FULL));
    s.kp_target  = KT_SETTING;
    s.kp_setting = SET_RUDDER_FULL;
}

bool lk_pressed(void)
{
    return s_lk.pressed != LK_P_NONE;
}

void lk_cancel(void)
{
    if (s_lk.pressed != LK_P_NONE) {
        s_lk.pressed = LK_P_NONE;
        ++s.ctrl_rev;
    }
}

/**
 * @brief The key at a place.
 * @param x the place, px
 * @param y the place, px
 * @return LK_P_TRAVEL, LK_P_FULL, LK_P_READY, or LK_P_CARD beside them
 */
static uint8_t key_at(int x, int y)
{
    if (gfx_rect_contains(lk_key_rect(), x, y)) {
        return (uint8_t)LK_P_TRAVEL;
    }
    return !lk_shown() ? (uint8_t)LK_P_NONE
           : full_typed() && gfx_rect_contains(lk_full_rect(), x, y)
               ? (uint8_t)LK_P_FULL
           : gfx_rect_contains(lk_ready_rect(), x, y) ? (uint8_t)LK_P_READY
                                                      : (uint8_t)LK_P_CARD;
}

bool lk_down(const touch_event_t *evt)
{
    if (evt == NULL || !lk_shown()
        || !gfx_rect_contains(ready_card_rect(), evt->point.x,
                              evt->point.y)) {
        return false;
    }
    /* The keypad opens over no press held elsewhere, whose release it would
     * take. */
    const uint8_t at = key_at(evt->point.x, evt->point.y);
    if (s_lk.pressed == LK_P_NONE && at != LK_P_CARD && !svs_press_held()) {
        press(at, evt->point.id);
    }
    return true;
}

bool lk_rest(const touch_event_t *evt)
{
    if (evt == NULL || s_lk.pressed == LK_P_NONE
        || evt->point.id != s_lk.press_id) {
        return false;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return true;
    }
    const uint8_t was = s_lk.pressed;
    s_lk.pressed = LK_P_NONE;
    ++s.ctrl_rev;
    if (!touch_event_is_tap_up(evt)
        || key_at(evt->point.x, evt->point.y) != was) {
        return true;
    }
    if (svs_press_held()) {
        ui_action_refused(TR(FOOT_PRESS_HELD));
    } else if (was == LK_P_FULL) {
        open_full();
    } else if (was == LK_P_READY) {
        lk_close();
    } else {
        s_lk.open = !s_lk.open;
    }
    return true;
}

