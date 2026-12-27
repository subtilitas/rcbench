/**
 * @file
 * @brief IOMCU: the state, the touches, the drawing and the screen's
 *        table.  See iomcu_screen.h.
 *
 * The body below the band, 1024px wide.  Left, from x 16, 560px wide:
 * LOGIC ANALYSER in the heading face at y 12; the image at y 52 in the body
 * face; what the LA does in the label face from y 92, 24px a line; under
 * the LA image the capture's 4 lines from y 228, 32px apart, and the save's
 * line at y 372; under the normal image, for an IOmcu asked about, RBMOD
 * CARRIER in the heading face at y 228, its answer at y 264, ASK AGAIN
 * 408 x 56px at y 296 and its reason at y 360.  Right, from x 600, 408px wide: under the normal image
 * HOLD 2s: INSTALL LOGIC ANALYSER, 64px tall, at y 12 and its reason at
 * y 84; under the LA image PIN at y 12 ("-" and "+" 64 x 56px, the pin
 * between them), MODE's two tabs 56px tall at y 80, ARM and STOP 200 x
 * 64px at y 148, SAVE TO CARD 56px tall at y 224, and HOLD 2s: BACK TO
 * NORMAL IMAGE 64px tall at y 412.
 *
 * SPDX-License-Identifier: MIT
 */

#include "iomcu_screen.h"

#include <stdio.h>
#include <string.h>

#include "board_ask.h"
#include "link_pages_la.h"
#include "settings_screen.h"
#include "touch_types.h"
#include "ui_layout.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_tabs.h"
#include "ui_theme.h"
#include "ui_widgets.h"

#define IM_LX      16   /**< the left column's edge, px */
#define IM_LW      560  /**< its width, px */
#define IM_HEAD_Y  12   /**< LOGIC ANALYSER's top, px */
#define IM_IMG_Y   52   /**< the image's line, px */
#define IM_ABOUT_Y 92   /**< what the LA does, px */
#define IM_PITCH   24   /**< its lines' pitch, px */
#define IM_CAP_Y   228  /**< the capture's first line, px */
#define IM_CAP_P   32   /**< the capture's lines' pitch, px */
#define IM_SAVE_Y  372  /**< the save's line, px */
#define IM_RX      600  /**< the right column's edge, px */
#define IM_RW      408  /**< its width, px */
#define IM_HOLD_H  64   /**< a hold's height, px */
#define IM_WHY_Y   84   /**< the install's reason, px */
#define IM_ROW_H   56   /**< PIN's, MODE's and SAVE's height, px */
#define IM_KEY_W   64   /**< PIN's "-" and "+", px */
#define IM_MODE_Y  80   /**< MODE's top, px */
#define IM_ARM_Y   148  /**< ARM's and STOP's top, px */
#define IM_ARM_W   200  /**< ARM's and STOP's width, px */
#define IM_SAVEB_Y 224  /**< SAVE TO CARD's top, px */
#define IM_RB_Y    IM_CAP_Y /**< RBMOD CARRIER's top, px */
#define IM_RB_SAY  264  /**< its answer's top, px */
#define IM_RB_ASK  296  /**< ASK AGAIN's top, px */
#define IM_RB_WHY  360  /**< ASK AGAIN's reason, px */
#define IM_BACK_Y  412  /**< HOLD 2s: BACK TO NORMAL IMAGE's top, px */
/** @brief The body row 4px above the alert band. */
#define IM_FLOOR   (UI_ALERT_Y - UI_BAND_H - 4)

_Static_assert(IM_LX + IM_LW < IM_RX, "the columns do not touch");
_Static_assert(IM_RX + IM_RW <= UI_PANEL_W - 16,
               "the right column ends 16px from the right edge");
_Static_assert(IM_BACK_Y + IM_HOLD_H <= IM_FLOOR,
               "the hold back ends over the alert band");
_Static_assert(IM_SAVE_Y + 24 <= IM_FLOOR, "the save's line ends over it");
_Static_assert(IM_ROW_H >= UI_TAP_MIN, "a row is a tap target");
_Static_assert(IM_HOLD_H >= UI_TAP_MIN, "a hold is a tap target");
_Static_assert(IM_KEY_W >= UI_TAP_MIN, "a key is a tap target");

/** @brief The screen's state. */
typedef struct {
    iomcu_view_t view;        /**< what the panel handed over         */
    int          hit;         /**< the part the press began on, or -1 */
    uint8_t      press_id;    /**< the press's contact                */
    bool         have_press;  /**< a press is on a part               */
    bool         held;        /**< the contact of a done hold is down */
    uint8_t      held_id;     /**< its id                             */
    ui_hold_t    hold;        /**< the hold of the image switch       */
    ui_tabs_t    mode;        /**< MODE                               */
    uint8_t      pin;         /**< the GPIO PIN shows                 */
    iomcu_cmd_t  cmd;         /**< the command not taken yet          */
    unsigned     drawn_mask;  /**< the buffers that hold the frame    */
} iomcu_screen_t;

/** @brief The screen, the frame task's. */
static iomcu_screen_t v;

void iomcu_screen_invalidate(void) { v.drawn_mask = 0u; }

bool iomcu_screen_shuts(ui_screen_id_t id)
{
    switch (id) {
    case SCREEN_MOTOR:
    case SCREEN_SERVO:
    case SCREEN_ANALYSER:
    case SCREEN_BALANCE:
    case SCREEN_OUTPUTS:
    case SCREEN_SUPPLY:
    case SCREEN_SERVO_LIVE:
    case SCREEN_SERVO_SWEEP:
    case SCREEN_SERVO_TEST:
    case SCREEN_SERVO_LIMRUN:
    case SCREEN_SERVO_RUDDER:
    case SCREEN_SERVO_RAUTO:
    case SCREEN_SERVO_KST:
    case SCREEN_SERVO_HITEC:
        return true;
    default:
        return false;
    }
}

gfx_rect_t iomcu_screen_part(iomcu_part_t part)
{
    switch (part) {
    case IOMCU_PART_INSTALL:
        return gfx_rect_make(IM_RX, IM_HEAD_Y, IM_RW, IM_HOLD_H);
    case IOMCU_PART_PIN_DOWN:
        return gfx_rect_make(IM_RX, IM_HEAD_Y, IM_KEY_W, IM_ROW_H);
    case IOMCU_PART_PIN_UP:
        return gfx_rect_make(IM_RX + IM_RW - IM_KEY_W, IM_HEAD_Y, IM_KEY_W,
                             IM_ROW_H);
    case IOMCU_PART_EDGE:
        return gfx_rect_make(IM_RX, IM_MODE_Y, IM_RW / 2 - 2, IM_ROW_H);
    case IOMCU_PART_RAW:
        return gfx_rect_make(IM_RX + IM_RW / 2 + 2, IM_MODE_Y, IM_RW / 2 - 2,
                             IM_ROW_H);
    case IOMCU_PART_ARM:
        return gfx_rect_make(IM_RX, IM_ARM_Y, IM_ARM_W, IM_HOLD_H);
    case IOMCU_PART_STOP:
        return gfx_rect_make(IM_RX + IM_RW - IM_ARM_W, IM_ARM_Y, IM_ARM_W,
                             IM_HOLD_H);
    case IOMCU_PART_SAVE:
        return gfx_rect_make(IM_RX, IM_SAVEB_Y, IM_RW, IM_ROW_H);
    case IOMCU_PART_CARRIER:
        return gfx_rect_make(IM_LX, IM_RB_ASK, IM_RW, IM_ROW_H);
    case IOMCU_PART_NORMAL:
        return gfx_rect_make(IM_RX, IM_BACK_Y, IM_RW, IM_HOLD_H);
    default:
        return gfx_rect_make(0, 0, 0, 0);
    }
}

/**
 * @brief The index of the pin PIN shows in the view, or -1.
 * @return the index, from 0
 */
static int pin_index(void)
{
    for (int i = 0; i < (int)v.view.pin_count; ++i) {
        if (v.view.pins[i] == v.pin) {
            return i;
        }
    }
    return -1;
}

uint8_t iomcu_screen_pin(void)
{
    return (pin_index() >= 0) ? v.pin : 0xFFu;
}

bool iomcu_screen_raw(void) { return v.mode.selected == 1; }

/**
 * @brief The bench reports SAFE and no ARM is on its way: the control task
 *        refuses an IOmcu update for either.
 * @return true while SAFE with no ARM on its way
 */
static bool bench_safe(void)
{
    return !ui_router_status()->armed && !v.view.arming;
}

/**
 * @brief A capture waits or records.
 * @return true when one does
 */
static bool capturing(void)
{
    return v.view.state == (uint8_t)LINK_LA_WAIT
           || v.view.state == (uint8_t)LINK_LA_RUN;
}

/**
 * @brief A save fetches or writes.
 * @return true when one does
 */
static bool saving(void)
{
    return v.view.save == (uint8_t)IOMCU_SAVE_FETCH
           || v.view.save == (uint8_t)IOMCU_SAVE_WAIT
           || v.view.save == (uint8_t)IOMCU_SAVE_WRITE;
}

bool iomcu_screen_ready(iomcu_part_t part)
{
    const bool la = v.view.link_up && v.view.la_image && !v.view.switching;
    switch (part) {
    case IOMCU_PART_INSTALL:
        return v.view.link_up && !v.view.la_image && v.view.la_carried
               && !v.view.switching && bench_safe();
    case IOMCU_PART_NORMAL:
        return la && v.view.normal_carried && bench_safe() && !saving();
    case IOMCU_PART_CARRIER:
        return v.view.carrier != (uint8_t)BOARD_ASK_ROW_NONE
               && v.view.carrier_ready;
    case IOMCU_PART_PIN_DOWN:
        return la && !capturing() && pin_index() > 0;
    case IOMCU_PART_PIN_UP:
        return la && !capturing() && pin_index() >= 0
               && pin_index() + 1 < (int)v.view.pin_count;
    case IOMCU_PART_EDGE:
    case IOMCU_PART_RAW:
        return la && !capturing();
    case IOMCU_PART_ARM:
        return la && !capturing() && pin_index() >= 0
               && v.view.save != (uint8_t)IOMCU_SAVE_WRITE;
    case IOMCU_PART_STOP:
        return la && capturing();
    case IOMCU_PART_SAVE:
        return la && v.view.state == (uint8_t)LINK_LA_DONE && !saving();
    default:
        return false;
    }
}

/**
 * @brief Whether the view shows a part: the install and the carrier's row with
 *        the normal image, every other part with the logic analyser image.
 * @param part the part
 * @return true when the view shows a part
 */
static bool shown(iomcu_part_t part)
{
    if (part == IOMCU_PART_INSTALL) {
        return !v.view.la_image;
    }
    if (part == IOMCU_PART_CARRIER) {
        return !v.view.la_image
               && v.view.carrier != (uint8_t)BOARD_ASK_ROW_NONE;
    }
    return v.view.la_image;
}

/**
 * @brief The part at a point of the body that takes a press, or -1.
 * @param x the column, body pixels
 * @param y the line, body pixels
 * @return an iomcu_part_t
 */
static int hit_at(int x, int y)
{
    for (int p = (int)IOMCU_PART_INSTALL; p <= (int)IOMCU_PART_NORMAL; ++p) {
        if (shown((iomcu_part_t)p) && iomcu_screen_ready((iomcu_part_t)p)
            && gfx_rect_contains(iomcu_screen_part((iomcu_part_t)p), x, y)) {
            return p;
        }
    }
    return -1;
}

/**
 * @brief A command for the panel; a newer one replaces one not taken.
 * @param op the command; PIN and RAW go with it as they stand
 */
static void ask(iomcu_cmd_op_t op)
{
    v.cmd.op = op;
    v.cmd.pin = v.pin;
    v.cmd.raw = iomcu_screen_raw();
}

bool iomcu_screen_take(iomcu_cmd_t *out)
{
    if (v.cmd.op == IOMCU_CMD_NONE) {
        return false;
    }
    if (out != NULL) {
        *out = v.cmd;
    }
    v.cmd.op = IOMCU_CMD_NONE;
    return true;
}

/** @brief The press is over. */
static void drop_press(void)
{
    v.hit = -1;
    v.have_press = false;
}

/**
 * @brief PIN goes to a neighbour in the view's list of pins; at either end it
 *        stays.
 * @param d -1 for the pin before, 1 for the one after
 */
static void pin_step(int d)
{
    const int i = pin_index() + d;
    if (i >= 0 && i < (int)v.view.pin_count) {
        v.pin = v.view.pins[i];
    }
}

/**
 * @brief Whether a press is on one of the two holds, INSTALL and NORMAL.
 * @param hit an iomcu_part_t, -1 for no press
 * @return true when a press is on one of the two holds, INSTALL and NORMAL
 */
static bool is_hold(int hit)
{
    return hit == (int)IOMCU_PART_INSTALL || hit == (int)IOMCU_PART_NORMAL;
}

bool iomcu_screen_held(void) { return v.held; }

/**
 * @brief Takes a touch event.
 * @param evt the event; NULL is ignored
 */
static void event(const touch_event_t *evt)
{
    if (evt == NULL) {
        return;
    }
    const int x = evt->point.x, y = evt->point.y;
    if (evt->type != TOUCH_EVENT_MOVE && evt->point.id == v.held_id) {
        v.held = false;             /* lifted, or come down anew */
    }
    if (shown(IOMCU_PART_EDGE) && iomcu_screen_ready(IOMCU_PART_EDGE)
        && ui_tabs_event(&v.mode, evt)) {
        iomcu_screen_invalidate();
        return;
    }
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (v.have_press) {
            return;
        }
        v.hit = hit_at(x, y);
        if (v.hit < 0 || v.hit == (int)IOMCU_PART_EDGE
            || v.hit == (int)IOMCU_PART_RAW) {
            v.hit = -1;
            return;
        }
        v.have_press = true;
        v.press_id = evt->point.id;
        if (v.hit == (int)IOMCU_PART_INSTALL) {
            ui_hold_begin(&v.hold, TX_HOLD_HINT_LA_INSTALL);
        } else if (v.hit == (int)IOMCU_PART_NORMAL) {
            ui_hold_begin(&v.hold, TX_HOLD_HINT_LA_NORMAL);
        } else if (v.hit == (int)IOMCU_PART_STOP) {
            /* STOP acts on the touch. */
            ask(IOMCU_CMD_STOP);
        }
        iomcu_screen_invalidate();
        return;
    }
    if (!v.have_press || evt->point.id != v.press_id) {
        return;
    }
    const gfx_rect_t r = iomcu_screen_part((iomcu_part_t)v.hit);
    if (evt->type == TOUCH_EVENT_MOVE) {
        if (is_hold(v.hit) && !gfx_rect_contains(r, x, y)
            && ui_hold_leave(&v.hold)) {
            drop_press();
            iomcu_screen_invalidate();
        }
        return;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return;
    }
    const int hit = v.hit;
    drop_press();
    iomcu_screen_invalidate();
    if (is_hold(hit)) {
        (void)ui_hold_end(&v.hold, evt, r);
        return;
    }
    if (!touch_event_is_tap_up(evt) || hit_at(x, y) != hit) {
        return;
    }
    switch ((iomcu_part_t)hit) {
    case IOMCU_PART_PIN_DOWN: pin_step(-1);         break;
    case IOMCU_PART_PIN_UP:   pin_step(1);          break;
    case IOMCU_PART_ARM:      ask(IOMCU_CMD_ARM);   break;
    case IOMCU_PART_SAVE:     ask(IOMCU_CMD_SAVE);  break;
    case IOMCU_PART_CARRIER:  ask(IOMCU_CMD_CARRIER); break;
    default:                                        break;
    }
}

/**
 * @brief A frame: the hold.
 * @param dt_s the frame's time, s
 */
static void tick(float dt_s)
{
    if (v.hold.down || v.hold.flash_ms > 0) {
        iomcu_screen_invalidate();
    }
    ui_hold_flash_step(&v.hold, dt_s);
    if (!is_hold(v.hit)) {
        return;
    }
    if (!iomcu_screen_ready((iomcu_part_t)v.hit)) {
        if (ui_hold_left(&v.hold)) {
            drop_press();
        }
        return;
    }
    if (ui_hold_tick(&v.hold, dt_s)) {
        ask(v.hit == (int)IOMCU_PART_INSTALL ? IOMCU_CMD_INSTALL
                                             : IOMCU_CMD_NORMAL);
        /* The press itself goes as the switch greys the button. */
        v.held = true;
        v.held_id = v.press_id;
        ui_hold_reached(&v.hold);
        iomcu_screen_invalidate();
    }
}

/** @brief Touch events were lost: the press goes. */
static void cancel(void)
{
    if (is_hold(v.hit)) {
        (void)ui_hold_left(&v.hold);
    }
    ui_tabs_cancel(&v.mode);
    drop_press();
    v.held = false;
    iomcu_screen_invalidate();
}

/** @brief MODE's two tabs. */
static void mode_init(void)
{
    /* Mode names, English in every language. */
    static const char *const k_modes[2] = { "EDGE", "RAW 1MHz" };
    const gfx_rect_t e = iomcu_screen_part(IOMCU_PART_EDGE);
    ui_tabs_init(&v.mode, k_modes, 2,
                 gfx_rect_make(e.x, e.y, IM_RW, IM_ROW_H));
}

/** @brief The screen's state at start. */
static void reset(void)
{
    memset(&v, 0, sizeof(v));
    v.hit = -1;
    v.pin = 0xFFu;
    ui_hold_reset(&v.hold);
    mode_init();
}

/** @brief Shown: nothing held. */
static void enter(void)
{
    drop_press();
    ui_hold_reset(&v.hold);
    ui_tabs_cancel(&v.mode);
    iomcu_screen_invalidate();
}

/** @brief Left: back on SETUP the hub shows as it was left. */
static void leave(void)
{
    drop_press();
    v.held = false;
    ui_hold_reset(&v.hold);
    ui_tabs_cancel(&v.mode);
    if (ui_router_leaving_to() == SCREEN_SETUP) {
        settings_screen_resume();
    }
}

/**
 * @brief Whether two views draw the same, field by field: the struct has
 *        padding, so its bytes do not say.
 * @param a One view.
 * @param b The other.
 * @return true when every field matches.
 */
static bool view_same(const iomcu_view_t *a, const iomcu_view_t *b)
{
    return a->link_up == b->link_up && a->la_image == b->la_image
           && a->la_carried == b->la_carried
           && a->normal_carried == b->normal_carried
           && a->carrier == b->carrier
           && a->carrier_ready == b->carrier_ready
           && a->switching == b->switching && a->arming == b->arming
           && a->state == b->state
           && a->format == b->format && a->end == b->end && a->ref == b->ref
           && a->count == b->count && a->trig == b->trig
           && a->save == b->save && a->why == b->why
           && a->number == b->number && a->blocks == b->blocks
           && a->blocks_total == b->blocks_total
           && a->pin_count == b->pin_count
           && memcmp(a->pins, b->pins, sizeof(a->pins)) == 0;
}

void iomcu_screen_set_view(const iomcu_view_t *nv)
{
    if (nv == NULL) {
        return;
    }
    if (!view_same(nv, &v.view)) {
        v.view = *nv;
        if (v.view.pin_count > IOMCU_PINS_MAX) {
            v.view.pin_count = (uint8_t)IOMCU_PINS_MAX;
        }
        iomcu_screen_invalidate();
    }
    if (pin_index() < 0 && v.view.pin_count > 0u) {
        v.pin = v.view.pins[0];
    }
}

/**
 * @brief One line of the left column.
 * @param c the canvas
 * @param y the line's top
 * @param t the text
 * @param f its face
 * @param ink its colour
 */
static void line(gfx_canvas_t *c, int y, const char *t, const gfx_font_t *f,
                 gfx_color_t ink)
{
    gfx_text_in(c, gfx_rect_make(IM_LX, y, IM_LW, gfx_text_height(f, 1)), t,
                f, ink, 1, GFX_ALIGN_LEFT);
}

/**
 * @brief LA_CTL STATE in words.
 * @return the text, in the language showing
 */
static const char *state_text(void)
{
    switch (v.view.state) {
    case LINK_LA_WAIT: return TR(IOM_ST_WAIT);
    case LINK_LA_RUN:  return TR(IOM_ST_RUN);
    case LINK_LA_DONE: return TR(IOM_ST_DONE);
    default:           return TR(IOM_ST_IDLE);
    }
}

/**
 * @brief LA_CTL END in words.
 * @return the text, "-" when no capture has ended
 */
static const char *end_text(void)
{
    switch (v.view.end) {
    case LINK_LA_END_FULL:    return TR(IOM_END_FULL);
    case LINK_LA_END_STOP:    return "STOP";
    case LINK_LA_END_ARMED:   return "ARM";
    case LINK_LA_END_TIMEOUT: return TR(IOM_END_TIMEOUT);
    case LINK_LA_END_PIN:     return TR(IOM_END_PIN);
    default:                  return "-";
    }
}

/**
 * @brief Why a save failed, in words.
 * @return the text, "-" for no reason
 */
static const char *why_text(void)
{
    switch (v.view.why) {
    case IOMCU_WHY_NO_CARD: return TR(IOM_WHY_NO_CARD);
    case IOMCU_WHY_FULL:    return TR(IOM_WHY_FULL);
    case IOMCU_WHY_CARD:    return TR(IOM_WHY_CARD);
    case IOMCU_WHY_LINK:    return TR(IOM_WHY_LINK);
    case IOMCU_WHY_FETCH:   return TR(IOM_WHY_FETCH);
    case IOMCU_WHY_MEMORY:  return TR(IOM_WHY_MEMORY);
    case IOMCU_WHY_STOPPED: return TR(IOM_WHY_STOPPED);
    case IOMCU_WHY_NOTHING: return TR(IOM_WHY_NOTHING);
    default:                return "-";
    }
}

/**
 * @brief The capture's lines and the save's.
 * @param c the canvas
 */
static void draw_capture(gfx_canvas_t *c)
{
    char buf[64];
    const bool raw = v.view.format == (uint8_t)LINK_LA_FMT_RAW4
                     || v.view.format == (uint8_t)LINK_LA_FMT_RAW8;
    (void)snprintf(buf, sizeof(buf), TR(IOM_STATE), state_text());
    line(c, IM_CAP_Y, buf, UI_FONT_BODY, UI_TEXT);
    (void)snprintf(buf, sizeof(buf), raw ? TR(IOM_SAMPLES) : TR(IOM_EVENTS),
                   (unsigned long)v.view.count);
    line(c, IM_CAP_Y + IM_CAP_P, buf, UI_FONT_BODY, UI_TEXT);
    if (v.view.trig == LINK_LA_NO_TRIG) {
        (void)snprintf(buf, sizeof(buf), "%s", TR(IOM_TRIG_NONE));
    } else {
        (void)snprintf(buf, sizeof(buf),
                       raw ? TR(IOM_TRIG_SAMPLE) : TR(IOM_TRIG_EVENT),
                       (unsigned long)v.view.trig);
    }
    line(c, IM_CAP_Y + 2 * IM_CAP_P, buf, UI_FONT_BODY, UI_TEXT);
    (void)snprintf(buf, sizeof(buf), TR(IOM_END), end_text());
    line(c, IM_CAP_Y + 3 * IM_CAP_P, buf, UI_FONT_BODY, UI_TEXT);

    gfx_color_t ink = UI_TEXT;
    switch (v.view.save) {
    case IOMCU_SAVE_FETCH:
        (void)snprintf(buf, sizeof(buf), TR(IOM_SAVE_FETCH),
                       (unsigned long)v.view.blocks,
                       (unsigned long)v.view.blocks_total);
        break;
    case IOMCU_SAVE_WAIT:
        (void)snprintf(buf, sizeof(buf), "%s", TR(IOM_SAVE_WAIT));
        ink = UI_WARN;
        break;
    case IOMCU_SAVE_WRITE:
        (void)snprintf(buf, sizeof(buf), "%s", TR(IOM_SAVE_WRITE));
        break;
    case IOMCU_SAVE_DONE:
        (void)snprintf(buf, sizeof(buf), TR(IOM_SAVE_DONE),
                       (unsigned)v.view.number);
        ink = UI_OK;
        break;
    case IOMCU_SAVE_FAILED:
        (void)snprintf(buf, sizeof(buf), TR(IOM_SAVE_FAILED), why_text());
        ink = UI_DANGER;
        break;
    default:
        buf[0] = '\0';
        break;
    }
    line(c, IM_SAVE_Y, buf, UI_FONT_LABEL, ink);
}

/**
 * @brief The left column.
 * @param c the canvas
 */
static void draw_left(gfx_canvas_t *c)
{
    line(c, IM_HEAD_Y, TR(IOM_HEAD), UI_FONT_HEAD, UI_ACCENT);
    const char *img = !v.view.link_up ? TR(IOM_IMG_NONE)
                      : v.view.la_image ? TR(IOM_IMG_LA)
                                        : TR(IOM_IMG_NORMAL);
    line(c, IM_IMG_Y, img, UI_FONT_BODY,
         v.view.la_image ? UI_WARN : UI_TEXT);
    (void)ui_text_wrap(c, gfx_rect_make(IM_LX, IM_ABOUT_Y, IM_LW,
                                        gfx_text_height(UI_FONT_LABEL, 1)),
                       IM_PITCH, TR(IOM_ABOUT), UI_FONT_LABEL, UI_TEXT_DIM);
    if (v.view.la_image && v.view.link_up) {
        draw_capture(c);
    }
}

/**
 * @brief Why the install takes no press.
 * @return the text, "" when it takes one
 */
static const char *install_why(void)
{
    if (v.view.switching) {
        return TR(IOM_WHY_SWITCHING);
    }
    if (!v.view.link_up) {
        return TR(IOM_IMG_NONE);
    }
    if (!v.view.la_carried) {
        return TR(IOM_WHY_NOT_CARRIED);
    }
    if (!bench_safe()) {
        return v.view.arming ? TR(IOM_WHY_ARMING) : TR(IOM_WHY_ARMED);
    }
    return "";
}

/**
 * @brief The right column under the normal image.
 * @param c the canvas
 */
static void draw_install(gfx_canvas_t *c)
{
    const bool ready = iomcu_screen_ready(IOMCU_PART_INSTALL);
    ui_hold_button(c, iomcu_screen_part(IOMCU_PART_INSTALL),
                   TR(IOM_INSTALL), UI_PANEL_HI, UI_OK, &v.hold,
                   v.have_press && v.hit == (int)IOMCU_PART_INSTALL, ready,
                   UI_FONT_LABEL);
    if (!ready) {
        (void)ui_text_wrap(c, gfx_rect_make(IM_RX, IM_WHY_Y, IM_RW,
                                            gfx_text_height(UI_FONT_LABEL,
                                                            1)),
                           IM_PITCH, install_why(), UI_FONT_LABEL,
                           UI_TEXT_DIM);
    }
}

/**
 * @brief A plain button.
 * @param c the canvas
 * @param p the part it stands for
 * @param label its label
 * @param fill its colour when free
 */
static void button(gfx_canvas_t *c, iomcu_part_t p, const char *label,
                   gfx_color_t fill)
{
    ui_button_font(c, iomcu_screen_part(p), label, fill,
                   v.have_press && v.hit == (int)p, iomcu_screen_ready(p),
                   UI_FONT_LABEL);
}

/**
 * @brief RBMOD CARRIER in the left column: the answer to the question of
 *        board_ask.h and ASK AGAIN; nothing for an IOmcu the question is
 *        not put about.
 * @param c the canvas
 */
static void draw_carrier(gfx_canvas_t *c)
{
    if (!shown(IOMCU_PART_CARRIER)) {
        return;
    }
    const bool offered = v.view.carrier == (uint8_t)BOARD_ASK_ROW_OFFERED;
    line(c, IM_RB_Y, TR(IOM_RB_HEAD), UI_FONT_HEAD, UI_ACCENT);
    line(c, IM_RB_SAY,
         offered ? TR(IOM_RB_OFFERED)
         : v.view.carrier == (uint8_t)BOARD_ASK_ROW_YES ? TR(IOM_RB_YES)
         : v.view.carrier == (uint8_t)BOARD_ASK_ROW_NO ? TR(IOM_RB_NO)
                                                       : TR(IOM_RB_OPEN),
         UI_FONT_LABEL, UI_TEXT);
    button(c, IOMCU_PART_CARRIER, TR(IOM_RB_ASK), UI_PANEL_HI);
    if (!offered && !iomcu_screen_ready(IOMCU_PART_CARRIER)) {
        line(c, IM_RB_WHY, TR(IOM_RB_WAIT), UI_FONT_LABEL, UI_TEXT_DIM);
    }
}

/**
 * @brief The right column under the LA image.
 * @param c the canvas
 */
static void draw_controls(gfx_canvas_t *c)
{
    button(c, IOMCU_PART_PIN_DOWN, "-", UI_PANEL_HI);
    button(c, IOMCU_PART_PIN_UP, "+", UI_PANEL_HI);
    char pin[24];
    if (iomcu_screen_pin() != 0xFFu) {
        (void)snprintf(pin, sizeof(pin), TR(IOM_PIN), (unsigned)v.pin);
    } else {
        (void)snprintf(pin, sizeof(pin), "%s", TR(IOM_PIN_NONE));
    }
    gfx_text_in(c, gfx_rect_make(IM_RX + IM_KEY_W, IM_HEAD_Y,
                                 IM_RW - 2 * IM_KEY_W, IM_ROW_H),
                pin, UI_FONT_HEAD, UI_TEXT, 1, GFX_ALIGN_CENTER);
    ui_tabs_render_locked(&v.mode, c, !iomcu_screen_ready(IOMCU_PART_EDGE));
    button(c, IOMCU_PART_ARM, "ARM",
           ui_action_fill(iomcu_screen_ready(IOMCU_PART_ARM)
                              ? UI_ACTION_AVAILABLE : UI_ACTION_REFUSED));
    button(c, IOMCU_PART_STOP, "STOP",
           ui_action_fill(iomcu_screen_ready(IOMCU_PART_STOP)
                              ? UI_ACTION_ACTIVE : UI_ACTION_REFUSED));
    button(c, IOMCU_PART_SAVE, TR(IOM_SAVE), UI_PANEL_HI);
    ui_hold_button(c, iomcu_screen_part(IOMCU_PART_NORMAL), TR(IOM_NORMAL),
                   UI_PANEL_HI, UI_OK, &v.hold,
                   v.have_press && v.hit == (int)IOMCU_PART_NORMAL,
                   iomcu_screen_ready(IOMCU_PART_NORMAL), UI_FONT_LABEL);
}

/**
 * @brief Drawn whole once per framebuffer and through a hold.
 * @param c the canvas
 * @param buffer_index the framebuffer drawn into, 0 or 1
 */
static void render(gfx_canvas_t *c, int buffer_index)
{
    const unsigned bit = 1u << (buffer_index & 1);
    if ((v.drawn_mask & bit) != 0u) {
        return;
    }
    gfx_clear(c, UI_BG);
    draw_left(c);
    if (v.view.la_image) {
        draw_controls(c);
    } else {
        draw_install(c);
        draw_carrier(c);
    }
    ui_hold_ghost(c, &v.hold);
    if (v.hold.flash_ms > 0 || v.hold.down) {
        v.drawn_mask = 0u;
    } else {
        v.drawn_mask |= bit;
    }
}

/**
 * @brief STOP while a capture waits or records: the router hands its press
 *        through the alert band.
 * @param x The press, body coordinates.
 * @param y The press, body coordinates.
 * @return true on STOP while it takes a press.
 */
static bool safe_at(int x, int y)
{
    return shown(IOMCU_PART_STOP) && iomcu_screen_ready(IOMCU_PART_STOP)
           && gfx_rect_contains(iomcu_screen_part(IOMCU_PART_STOP), x, y);
}

/** @brief Nothing covers the screen. @return always false. */
static bool covered(void) { return false; }

/** @brief The screen, for the router. */
static const ui_screen_t k_screen = {
    .title   = "IOMCU",
    .covered = covered,
    .reset   = reset,
    .enter   = enter,
    .leave   = leave,
    .tick    = tick,
    .event   = event,
    .cancel  = cancel,
    .render  = render,
    .safe_at = safe_at,
};

const ui_screen_t *iomcu_screen(void) { return &k_screen; }
