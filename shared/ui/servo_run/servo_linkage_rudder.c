/**
 * @file
 * @brief The linkage check on RUDDER, for a servo that is not programmed:
 *        the surface's MAX of each side against the deflection wanted.  See
 *        servo_linkage_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "gfx_key.h"
#include "settings.h"
#include "ui_keypad.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"
#include "servo_linkage_int.h"
#include "servo_rudder_int.h"

#define LR_X     (PAD + 10)     /**< The card's inner column.             */
#define LR_KEY_Y (CARD_Y + 376) /**< TRAVEL USED under the state lines.   */
#define LR_TGT_Y (CARD_Y + 112) /**< The targets, in LENGTH's row.        */
#define LR_TGT_W 245            /**< One of them, px.                     */
#define LR_TGT_GAP 10           /**< Between the two, px.                 */
#define LR_BACK_Y (CARD_Y + 232) /**< BACK, in ZERO's row.                */
#define LR_BACK_X (LR_X + 340)  /**< Right of RESET MAX.                  */
#define LR_BACK_W 160           /**< As wide as ZERO, px.                 */
#define LR_LINE_Y (CARD_Y + 286) /**< The first line of the figures.      */
#define LR_LINES  7             /**< The lines at most.                   */

_Static_assert(LR_KEY_Y + UI_TAP_MIN <= CARD_FLOOR,
               "the key ends above the footer");
_Static_assert(LR_LINE_Y + LR_LINES * 20 <= CARD_FLOOR,
               "the lines end above the footer");
_Static_assert(2 * LR_TGT_W + LR_TGT_GAP == 500,
               "the two targets fill LENGTH's row");

/** @brief The view's controls. */
enum {
    LR_P_NONE = 0, /**< no press                    */
    LR_P_KEY,      /**< TRAVEL USED                 */
    LR_P_LO,       /**< the target of the - side    */
    LR_P_HI,       /**< the target of the + side    */
    LR_P_BACK,     /**< BACK                        */
    LR_P_COUNT     /**< the count                   */
};

/** @brief The view's state. */
typedef struct {
    bool    open;     /**< opened by TRAVEL USED         */
    uint8_t pressed;  /**< LR_P_*                        */
    uint8_t press_id; /**< that contact's track id       */
} lr_state_t;

/** @brief The one view. */
static lr_state_t s_lr;

/** @brief The two targets' settings, the - side first. */
static const uint16_t k_set[2] = { SET_RUDDER_DEFL_LO, SET_RUDDER_DEFL_HI };

void lkr_cancel(void)
{
    if (s_lr.pressed != LR_P_NONE) {
        s_lr.pressed = LR_P_NONE;
        ++s.ctrl_rev;
    }
}

void lkr_close(void)
{
    memset(&s_lr, 0, sizeof(s_lr));
    ++s.ctrl_rev;
}

bool lkr_viewed(void)
{
    return s_lr.open && s.fn == SERVO_FN_RUDDER;
}

bool lkr_pressed(void)
{
    return s_lr.pressed != LR_P_NONE;
}

bool lkr_now(servo_linkage_t *l)
{
    servo_linkage_side_t side[2];
    bool have = rudder_zeroed();
    for (int k = 0; k < 2; ++k) {
        float m = 0.0f;
        have = rudder_max(k, &m) && have;
        side[k] = (servo_linkage_side_t){ settings_get(k_set[k]), m, 0u };
    }
    servo_linkage_check(have ? side : NULL, 0u, 0u, l);
    return l->known;
}

gfx_rect_t lkr_rect(int k)
{
    const gfx_rect_t none = { 0, 0, 0, 0 };
    if (s.fn != SERVO_FN_RUDDER || (k == LR_P_KEY) == s_lr.open) {
        return none;
    }
    switch (k) {
    case LR_P_KEY:
        return (gfx_rect_t){ LR_X, LR_KEY_Y, RUD_SIDE_W, UI_TAP_MIN };
    case LR_P_LO:
    case LR_P_HI:
        return (gfx_rect_t){ (int16_t)(LR_X + (k - LR_P_LO)
                                                  * (LR_TGT_W + LR_TGT_GAP)),
                             LR_TGT_Y, LR_TGT_W, UI_TAP_MIN };
    case LR_P_BACK:
        return (gfx_rect_t){ LR_BACK_X, LR_BACK_Y, LR_BACK_W, UI_TAP_MIN };
    default:
        return none;
    }
}

gfx_rect_t lkr_lines_rect(void)
{
    return (gfx_rect_t){ LR_X, LR_LINE_Y, RUD_SIDE_W, LR_LINES * 20 };
}

/* ------------------------------------------------------------- the lines */

int lkr_line(int i, char *left, char *right)
{
    servo_linkage_t l;
    int ink = (int)UI_C_TEXT;
    left[0] = '\0';
    right[0] = '\0';
    if (!lkr_now(&l)) {
        if (i == 0) {
            snprintf(left, LK_TEXT, "%s",
                     rudder_zeroed() ? TR(LK_DRIVE) : TR(RUD_NOT_ZEROED));
        }
        return (int)UI_C_WARN;
    }
    if (i == 0) {
        const char *word = lk_word(&l, &ink);
        snprintf(left, LK_TEXT, "%u%% %s", (unsigned)l.used_pct % 1000u,
                 word);
    } else if (i <= 2) {
        const int k = i - 1;
        snprintf(left, LK_TEXT, TR(LK_SIDE_R), k == 0 ? '-' : '+',
                 (double)l.target_deg[k], (double)l.full_deg[k]);
        snprintf(right, 8u, "%u%%", (unsigned)l.side_pct[k] % 1000u);
    } else if (i < LR_LINES - 1) {
        lk_line(&l, (lk_line_t)((int)LK_L_HEAD + i - 3), left, right);
        ink = i == 3 ? (int)UI_C_TEXT_DIM : (int)UI_C_TEXT;
    } else if (i == LR_LINES - 1 && l.arm.x10 + l.horn.x10 != 0u) {
        snprintf(left, LK_TEXT, "%s", TR(LK_AGAIN_R));
        ink = (int)UI_C_TEXT_DIM;
    }
    return ink;
}

const char *lkr_key_text(char *buf, size_t n)
{
    servo_linkage_t l;
    if (lkr_now(&l)) {
        snprintf(buf, n, "%s %u%%", TR(LK_TITLE),
                 (unsigned)l.used_pct % 1000u);
    } else {
        snprintf(buf, n, "%s", TR(LK_TITLE));
    }
    return buf;
}

void lkr_draw_lines(gfx_canvas_t *c)
{
    const gfx_rect_t a = lkr_lines_rect();
    gfx_fill_rect(c, a.x, a.y, a.w, a.h, ui_theme_color(UI_C_PANEL));
    for (int i = 0; i < LR_LINES; ++i) {
        char left[LK_TEXT], right[8];
        const gfx_color_t ink =
            ui_theme_color((ui_color_id_t)lkr_line(i, left, right));
        const gfx_rect_t r = { a.x, (int16_t)(a.y + 20 * i), a.w, 20 };
        gfx_text_in(c, r, left, SV_FONT_LABEL, ink, 1, GFX_ALIGN_LEFT);
        gfx_text_in(c, r, right, SV_FONT_LABEL, ink, 1, GFX_ALIGN_RIGHT);
    }
}

void lkr_draw_key(gfx_canvas_t *c)
{
    char t[32];
    ui_button_font(c, lkr_rect(LR_P_KEY), lkr_key_text(t, sizeof(t)),
                   ui_theme_color(UI_C_PANEL_HI), s_lr.pressed == LR_P_KEY,
                   true, SV_FONT_LABEL);
}

void lkr_render(gfx_canvas_t *c)
{
    for (int k = 0; k < 2; ++k) {
        char t[32];
        snprintf(t, sizeof(t), TR(LK_TARGET), k == 0 ? '-' : '+',
                 (double)settings_get(k_set[k]));
        ui_button_font(c, lkr_rect(LR_P_LO + k), t,
                       ui_theme_color(UI_C_PANEL_SUNK),
                       s_lr.pressed == LR_P_LO + k, true, SV_FONT_LABEL);
    }
    ui_button_font(c, lkr_rect(LR_P_BACK), TR(LK_BACK),
                   ui_theme_color(UI_C_PANEL_HI), s_lr.pressed == LR_P_BACK,
                   true, SV_FONT_LABEL);
    lkr_draw_lines(c);
}

uint32_t lkr_sig(void)
{
    const uint32_t v[] = {
        lkr_viewed() ? 1u : 0u, s_lr.pressed,
        (uint32_t)lroundf(settings_get(k_set[0]) * 10.0f),
        (uint32_t)lroundf(settings_get(k_set[1]) * 10.0f),
    };
    return gfx_key_words(GFX_KEY_SEED, v, sizeof(v) / sizeof(v[0]));
}

/* ------------------------------------------------------------ the presses */

/** @brief The control at a place.  @param x px  @param y px  @return LR_P_* */
static uint8_t key_at(int x, int y)
{
    for (int k = LR_P_KEY; k < LR_P_COUNT; ++k) {
        if (gfx_rect_contains(lkr_rect(k), x, y)) {
            return (uint8_t)k;
        }
    }
    return (uint8_t)LR_P_NONE;
}

/** @brief A target's keypad over the left column.  @param k 0 the - side */
static void open_target(int k)
{
    const setting_def_t *d = settings_def(k_set[k]);
    ui_keypad_open(&s.kp, overlay_area(), ui_setting_label(k_set[k]),
                   d->unit, settings_get(k_set[k]), d->min, d->max,
                   decimals_of(k_set[k]));
    s.kp_target  = KT_SETTING;
    s.kp_setting = k_set[k];
}

bool lkr_down(const touch_event_t *evt)
{
    const uint8_t at = key_at(evt->point.x, evt->point.y);
    if (at == LR_P_NONE) {
        return false;
    }
    /* The keypad opens over no press held elsewhere, whose release it would
     * take. */
    if (!svs_press_held()) {
        s_lr.pressed  = at;
        s_lr.press_id = evt->point.id;
        ++s.ctrl_rev;
    }
    return true;
}

bool lkr_rest(const touch_event_t *evt)
{
    if (evt == NULL || s_lr.pressed == LR_P_NONE
        || evt->point.id != s_lr.press_id) {
        return false;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return true;
    }
    const uint8_t was = s_lr.pressed;
    s_lr.pressed = LR_P_NONE;
    ++s.ctrl_rev;
    if (!touch_event_is_tap_up(evt) || !rudder_shown()
        || key_at(evt->point.x, evt->point.y) != was) {
        return true;
    }
    if (svs_press_held()) {
        ui_action_refused(TR(FOOT_PRESS_HELD));
    } else if (was == LR_P_LO || was == LR_P_HI) {
        open_target(was - LR_P_LO);
    } else {
        s_lr.open = was == LR_P_KEY;
    }
    return true;
}
