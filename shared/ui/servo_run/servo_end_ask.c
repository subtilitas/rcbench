/**
 * @file
 * @brief The question on an end near the center.  See servo_end_ask.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_end_ask.h"
#include "servo_end_ask_test.h"

#include <stdio.h>
#include <string.h>

#include "gfx_key.h"
#include "prog5v_box.h"
#include "servo_limrun.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

/** @brief The text's inset from the area's edge, px. */
#define EA_IN     10
/** @brief A line's pitch, px. */
#define EA_LINE   22
/** @brief The first line under the title. */
#define EA_TEXT_Y 50
/** @brief The first side's line. */
#define EA_SIDE_Y 184
/** @brief And two lines lower, while the page says that one end left leaves
 *         both: such a question has no GO ON. */
#define EA_SIDE_LOW (EA_SIDE_Y + 2 * EA_LINE)
/** @brief From one side to the next. */
#define EA_SIDE_P 94
/** @brief A button's height. */
#define EA_BTN_H  56
/** @brief Between two buttons. */
#define EA_GAP    10

_Static_assert(EA_SIDE_Y + 2 * EA_SIDE_P + UI_BTN_H <= EA_H,
               "both sides and GO ON end inside the column");
_Static_assert(EA_SIDE_LOW + EA_SIDE_P + 26 + EA_BTN_H + EA_IN <= EA_H,
               "both sides end inside it under the longer text");
_Static_assert(EA_BTN_H >= UI_TAP_MIN && UI_BTN_H >= UI_TAP_MIN,
               "a finger's size");

static struct {
    ui_hold_t hold[3];  /**< by side, then GO ON                          */
    bool      have;     /**< a contact is on a button                     */
    uint8_t   id;       /**< which contact                                */
    uint8_t   part;     /**< an ea_part_t                                 */
    uint8_t   side;     /**< its side                                     */
    uint32_t  run_ms;   /**< the ask the press belongs to                 */
} ea; /**< the question's press and its holds: WRITE IT by side, GO ON */

bool ea_shown(void)
{
    return svs_lim_running()
           && svs_lim()->phase == SERVO_LIMRUN_PH_ASK_END;
}

/** @brief Whether a side is part of this question.  @param k the side
 *  @return true when a side is part of this question */
static bool asked(unsigned k)
{
    return svs_lim()->end[k].asked != (uint8_t)SERVO_LIMRUN_END_NOT_ASKED
           && (!svs_lim()->trial || k == svs_lim()->side);
}

/** @brief The row a side stands in: the first for a side alone.
 *  @param k the side  @return from 0 */
static int row_of(unsigned k)
{
    return k == SERVO_LIMRUN_HI && asked(SERVO_LIMRUN_LO) ? 1 : 0;
}

/** @brief The first side's line under the text of now.  @return its y */
static int side_y(void)
{
    return servo_limrun_all_or_none(svs_lim()) ? EA_SIDE_LOW : EA_SIDE_Y;
}

gfx_rect_t ea_rect(gfx_rect_t a, ea_part_t part, unsigned side)
{
    const gfx_rect_t none = { 0, 0, 0, 0 };
    const int w = a.w - 2 * EA_IN;
    if (!ea_shown()) {
        return none;
    }
    if (part == EA_GO) {
        return svs_lim()->go_due
                   ? gfx_rect_make(a.x + EA_IN,
                                   a.y + EA_SIDE_Y + 2 * EA_SIDE_P, w,
                                   UI_BTN_H)
                   : none;
    }
    if (side > SERVO_LIMRUN_HI
        || svs_lim()->end[side].asked != (uint8_t)SERVO_LIMRUN_END_WAITS) {
        return none;
    }
    const int half = (w - EA_GAP) / 2;
    return gfx_rect_make(a.x + EA_IN + (part == EA_LEAVE ? half + EA_GAP : 0),
                         a.y + side_y() + row_of(side) * EA_SIDE_P + 26, half,
                         EA_BTN_H);
}

const char *ea_supply_text(void)
{
    if (nr_on()) {
        /* Under the panel's grant the node asks nobody again. */
        return servo_run_node_go(NULL) ? TR(EA_SUP_GO) : TR(EA_SUP_NODE);
    }
    if (svs_lim()->cfg.family == (uint8_t)SERVO_LIMRUN_FAM_HITEC_D) {
        return TR(EA_SUP_STAYS);
    }
    if (lim_fixed_supply()) {
        return prog5v_box_on() ? TR(EA_SUP_GOING) : TR(EA_SUP_OFF);
    }
    return !svs_lim()->own_off    ? TR(EA_SUP_STAYS)
           : svs_lim()->off_seen  ? TR(EA_SUP_OFF)
                             : TR(EA_SUP_GOING);
}

/** @brief The time left for an answer.  @return s, rounded up */
static unsigned left_s(void)
{
    return (unsigned)((servo_limrun_ask_left(svs_lim(), test_now()) + 999u)
                      / 1000u);
}

/** @brief A side's name: its register where a run has found it, else the
 *         end.  @param k the side  @return the name */
static const char *side_name(unsigned k)
{
    const servo_limrun_end_t *e = &svs_lim()->end[k];
    if (!e->known) {
        return k == SERVO_LIMRUN_LO ? TR(LR_LOW_END) : TR(LR_HIGH_END);
    }
    return e->reg == (uint8_t)SERVO_LIMRUN_LEFT ? TR(EA_LEFT) : TR(EA_RIGHT);
}

/** @brief A paragraph.  @param c the canvas  @param a the area
 *  @param y its top  @param t the text  @param col its colour
 *  @return the y under it */
static int para(gfx_canvas_t *c, gfx_rect_t a, int y, const char *t,
                ui_color_id_t col)
{
    return y + EA_LINE
               * ui_text_wrap(c, gfx_rect_make(a.x + EA_IN, y, a.w - 2 * EA_IN,
                                               EA_LINE),
                              EA_LINE, t, SV_FONT_LABEL,
                              ui_theme_color(col));
}

/** @brief Whether a button is pressed.  @param part which  @param side its side
 *  @return true when a button is pressed */
static bool pressed(ea_part_t part, unsigned side)
{
    return ea.have && ea.part == (uint8_t)part && ea.side == side;
}

/** @brief A side: its end, and its two buttons or its answer.
 *  @param c the canvas  @param a the area  @param k the side */
static void draw_side(gfx_canvas_t *c, gfx_rect_t a, unsigned k)
{
    const servo_limrun_end_t *e = &svs_lim()->end[k];
    const int y = a.y + side_y() + row_of(k) * EA_SIDE_P;
    char b[96];
    (void)snprintf(b, sizeof(b), TR(EA_END), side_name(k), (unsigned)e->us,
                   (unsigned)e->value, (unsigned)e->of, (unsigned)e->pct);
    gfx_text(c, a.x + EA_IN, y, b, SV_FONT_LABEL, ui_theme_color(UI_C_TEXT),
             1);
    if (e->asked != (uint8_t)SERVO_LIMRUN_END_WAITS) {
        gfx_text(c, a.x + EA_IN, y + 26 + (EA_BTN_H - 20) / 2,
                 e->asked == (uint8_t)SERVO_LIMRUN_END_WRITE ? TR(EA_IS_WRITE)
                                                             : TR(EA_IS_LEFT),
                 SV_FONT_LABEL, ui_theme_color(UI_C_ACCENT), 1);
        return;
    }
    ui_action_hold(c, ea_rect(a, EA_WRITE, k), TR(EA_WRITE_IT),
                   UI_ACTION_AVAILABLE, UI_ACTION_WAITING, &ea.hold[k],
                   pressed(EA_WRITE, k), true, SV_FONT_LABEL);
    ui_button_font(c, ea_rect(a, EA_LEAVE, k), TR(EA_LEAVE_IT),
                   ui_theme_color(UI_C_PANEL_HI), pressed(EA_LEAVE, k), true,
                   SV_FONT_LABEL);
}

void ea_render(gfx_canvas_t *c, gfx_rect_t a)
{
    char b[96];
    if (!ea_shown()) {
        return;
    }
    ui_card_clear(c, a, ui_theme_color(UI_C_PANEL));
    gfx_text(c, a.x + EA_IN, a.y + 8,
             svs_lim()->trial || asked(0u) != asked(1u) ? TR(EA_TITLE)
                                                   : TR(EA_TITLE_TWO),
             &gfx_font_20x36, ui_theme_color(UI_C_WARN), 1);
    int y = para(c, a, a.y + EA_TEXT_Y, ea_supply_text(), UI_C_TEXT);
    y = para(c, a, y, TR(EA_CHECK), UI_C_WARN);
    if (svs_lim()->trial) {
        y = para(c, a, y, TR(EA_TRIAL), UI_C_TEXT);
    }
    if (servo_limrun_all_or_none(svs_lim())) {
        y = para(c, a, y, TR(EA_ALL_OR_NONE), UI_C_TEXT);
    }
    (void)snprintf(b, sizeof(b), TR(PB_ENDS_IN), left_s());
    (void)para(c, a, y, b, UI_C_TEXT_DIM);
    for (unsigned k = 0u; k < 2u; ++k) {
        if (asked(k)) {
            draw_side(c, a, k);
        }
    }
    if (svs_lim()->go_due) {
        ui_action_hold(c, ea_rect(a, EA_GO, 0u), TR(EA_GO_ON),
                       UI_ACTION_AVAILABLE, UI_ACTION_WAITING, &ea.hold[2],
                       pressed(EA_GO, 0u), true, SV_FONT_LABEL);
    }
}

/** @brief The hold of a button.  @param part EA_WRITE or EA_GO
 *  @param side the side  @return its place in ea.hold */
static unsigned hold_of(ea_part_t part, unsigned side)
{
    return part == EA_GO ? 2u : side;
}

/** @brief A press on a button.  @param evt the DOWN  @param a the area
 *  @return whether one was there */
static bool down(const touch_event_t *evt, gfx_rect_t a)
{
    for (unsigned i = 0u; i < 5u; ++i) {
        const ea_part_t part = i == 4u ? EA_GO : (ea_part_t)(i / 2u);
        const unsigned side = i == 4u ? 0u : i % 2u;
        const gfx_rect_t r = ea_rect(a, part, side);
        if (r.w > 0 && gfx_rect_contains(r, evt->point.x, evt->point.y)) {
            ea.have   = true;
            ea.id     = evt->point.id;
            ea.part   = (uint8_t)part;
            ea.side   = (uint8_t)side;
            ea.run_ms = svs_lim()->ask.from_ms;
            if (part != EA_LEAVE) {
                const unsigned h = hold_of(part, side);
                ui_hold_begin(&ea.hold[h], TX_HOLD_HINT_END_WRITE);
            }
            ++s.ctrl_rev;
            return true;
        }
    }
    return false;
}

bool ea_event(const touch_event_t *evt, gfx_rect_t a)
{
    if (evt == NULL || !ea_shown()) {
        ea_cancel();
        return false;
    }
    const int x = evt->point.x, y = evt->point.y;
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (ea.have && evt->point.id != ea.id) {
            return gfx_rect_contains(a, x, y);  /* one press at a time */
        }
        ea_cancel();                /* its UP went missing */
        return down(evt, a) || gfx_rect_contains(a, x, y);
    }
    if (!ea.have || evt->point.id != ea.id) {
        return false;
    }
    const ea_part_t part = (ea_part_t)ea.part;
    const unsigned side = ea.side;
    const gfx_rect_t r = ea_rect(a, part, side);
    const bool on = r.w > 0 && gfx_rect_contains(r, x, y);
    if (evt->type != TOUCH_EVENT_UP) {
        if (!on) {
            ea_cancel();            /* off the button: the press is over */
        }
        return true;
    }
    ea.have = false;
    ++s.ctrl_rev;
    if (part != EA_LEAVE) {
        (void)ui_hold_end(&ea.hold[hold_of(part, side)], evt, r);
    } else if (on && touch_event_is_tap_up(evt)
               && ea.run_ms == svs_lim()->ask.from_ms) {
        (void)lim_answer_end((uint8_t)side, false);
    }
    return true;
}

void ea_tick(float dt_s)
{
    if (!ea_shown() || (ea.have && ea.run_ms != svs_lim()->ask.from_ms)) {
        ea_cancel();
    }
    for (unsigned i = 0u; i < 3u; ++i) {
        ui_hold_t *h = &ea.hold[i];
        if (h->down || ui_hold_flashing(h)) {
            ++s.ctrl_rev;
        }
        ui_hold_flash_step(&ea.hold[i], dt_s);
        /* The hold's own 2s and nothing else says yes. */
        if (ui_hold_tick(h, dt_s) && ea.have) {
            ui_hold_spend(h);
            ea.have = false;
            if (i == 2u) {
                (void)lim_go_on();
            } else {
                (void)lim_answer_end((uint8_t)i, true);
            }
        }
    }
}

void ea_cancel(void)
{
    if (ea.have) {
        ++s.ctrl_rev;
    }
    ea.have = false;
    for (unsigned i = 0u; i < 3u; ++i) {
        (void)ui_hold_left(&ea.hold[i]);
    }
}

uint32_t ea_signature(void)
{
    if (!ea_shown()) {
        return 0u;
    }
    uint32_t h = GFX_KEY_SEED;
    const uint32_t f[] = {
        svs_lim()->end[0].asked, svs_lim()->end[1].asked,
        svs_lim()->go_due ? 1u : 0u,
        left_s(), svs_lim()->off_seen ? 1u : 0u, (uint32_t)prog5v_box_on(),
        ea.have ? 1u + ea.part * 2u + ea.side : 0u,
        (uint32_t)(ea.hold[0].held_s * 1000.0f),
        (uint32_t)(ea.hold[1].held_s * 1000.0f),
        (uint32_t)(ea.hold[2].held_s * 1000.0f),
        (uint32_t)ea.hold[0].flash_ms, (uint32_t)ea.hold[1].flash_ms,
        (uint32_t)ea.hold[2].flash_ms,
    };
    h = gfx_key_words(h, f, sizeof(f) / sizeof(f[0]));
    return h;
}
