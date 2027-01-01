/**
 * @file
 * @brief The RECEIVER screen's pass-through part.  See analyser_pass.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "analyser_pass.h"
#include "analyser_pass_test.h"
#include "analyser_map_int.h"

#include <stdio.h>
#include <string.h>

#include "analyser_supply_int.h"
#include "gfx_key.h"
#include "rx_pass_link.h"
#include "servo_screen.h"
#include "ui_value_gate.h"
#include "outputs_screen.h"
#include "rx_pass_map.h"
#include "rxbus.h"
#include "rxbus_auto.h"
#include "ui_screen.h"
#include "ui_footer.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "link_pages_rx.h"

/** @brief The list's row pitch, px. */
#define ROW_PITCH 24
/** @brief The list's column pitch, px. */
#define COL_PITCH 220
/** @brief Cells of a row at most: `GPIO 13 <- CH16 1,830us REV`. */
#define ROW_CELLS 27u
/** @brief Rows to a column: 8, so 16 outputs fill two columns. */
#define COL_ROWS 8

/** @brief The press on the switch, or -1. */
static int s_press = -1;
/** @brief A signature of what was drawn last. */
static uint32_t s_sig;

/** @brief ARM's hold in the right slot. */
static ui_hold_t s_arm_hold;
/** @brief The contact on ARM or DISARM, or -1. */
static int s_arm_press = -1;
/** @brief The stamp of the ARM this screen asked and the bench has not
 *         answered, or 0. */
static uint32_t s_ask;
/** @brief The stamp of the ARM command in flight: kept past the 3s wait and
 *         past the end that gave up on it, until the bench answers it (it
 *         lands, or analyser_pass_arm_refused() names it) or it is
 *         withdrawn.  s_ask is only the visible wait. */
static uint32_t s_stamp;
/** @brief Seconds the ARM has waited. */
static float s_ask_s;
/** @brief This screen armed the bench, or asked to, and nothing has ended it
 *         since.  It ends only on an explicit end: the bench's refusal, a
 *         DISARM pressed here, or the bench seen ARMED and then SAFE (a stop
 *         or a disarm elsewhere); a wait that expires does not end it. */
static bool s_arm_here;
/** @brief The bench was seen ARMED while this screen owned the ARM. */
static bool s_seen_armed;
/** @brief An end event took the ARM back: a DISARM was sent, and an ARM that
 *         lands late (it may be in flight) is answered with another. */
static bool s_must_disarm;
/** @brief The screen's tick ran in this frame (analyser_pass_watch_idle()). */
static bool s_ticked;

/** @brief How long an ARM asked keeps the map locked, s: its 3s wait and the
 *         3.5s an ARM on its way when that ends can take to be taken back. */
#define MAP_LOCK_S 6.5f
/** @brief What is left of it, s. */
static float s_lock_s;

bool analyser_pass_arming(void)
{
    return s_arm_press >= 0
           || (s_lock_s > 0.0f && (s_arm_here || s_stamp != 0u));
}

void analyser_pass_drop_press(void)
{
    s_press = -1;
}

/** @brief The ownership of an ARM ends: an explicit end only. */
static void end_ownership(void)
{
    s_arm_here = false;
    s_seen_armed = false;
    s_must_disarm = false;
    s_ask = 0u;
    s_stamp = 0u;
    s_lock_s = 0.0f;
    servo_screen_rx_owner_end();
}

/**
 * @brief The one end of an ARM, called by every event that ends it: OFF, the
 *        screen left, touch lost, the 3s wait expired, the link lost, the
 *        pass-through gone for any reason (a refusal, a cut, a STOP).
 *
 * It withdraws an ARM the panel has not collected, posts a DISARM whenever
 * this screen owns an ARM or one may be in flight (once per end), and keeps
 * the ownership until the bench is seen SAFE after an ARM that may have
 * landed: nothing that lands late goes unanswered.  The ownership ends at
 * once only when nothing could land and the bench is SAFE.
 */
static void arm_end(void)
{
    const rx_pass_feed_t *f = rxp_ui_state();

    /* Whatever the reason, a hold still running ends with it: an ARM that
     * has not been posted yet must not follow an end. */
    if (s_arm_press >= 0) {
        (void)ui_hold_left(&s_arm_hold);
        s_arm_press = -1;
    }
    const bool withdrawn = servo_screen_rx_cancel();
    if (withdrawn) {
        s_stamp = 0u;                           /* never collected: no answer */
    }
    const bool in_flight = s_stamp != 0u;
    const bool stands = s_arm_here || s_ask != 0u || s_stamp != 0u;
    const bool keep = in_flight || f->armed_own || s_must_disarm;

    if (!stands) {
        return;
    }
    if (!(s_must_disarm && s_ask == 0u && !withdrawn)) {
        (void)servo_screen_rx_post(SERVO_CMD_DISARM, 0u);
    }
    s_ask = 0u;
    if (keep) {
        s_must_disarm = true;
    } else {
        end_ownership();
    }
}
/**
 * @brief The refusal of an ARM while the IOmcu's map is not the panel's:
 *        names the first output that differs.
 * @return The text, or NULL when the maps agree.
 */
static const char *map_mismatch(void)
{
    static char text[100];
    char name[8];
    const rx_pass_feed_t *f = rxp_ui_state();

    if (f->map_diff == 0u) {
        return NULL;
    }
    if (outputs_screen_read_state() != BIND_READ_OK) {
        return TR(RXP_MAP_UNREAD);
    }
    for (unsigned k = 0u; k < 16u; ++k) {
        if ((f->map_diff & (1u << k)) != 0u) {
            rxp_out_name(k, name, sizeof(name));
            (void)snprintf(text, sizeof(text), TR(RXP_ARM_MAPDIFF), name);
            return text;
        }
    }
    return NULL;
}

/**
 * @brief Why ARM would do nothing now: what greys it, ends a hold under way
 *        and shows on the press.
 * @return The reason; NULL when the hold goes.
 */
static const char *arm_why(void)
{
    if (rxp_ui_state()->armed || !rxp_ui_editable()) {
        return TR(RXP_REFUSE_ARMED);            /* from another screen */
    }
    return map_mismatch();
}

/** @brief How long an ARM may wait for the bench's answer, s. */
#define ARM_WAIT_S 3.0f

/**
 * @brief The middle slot, ARM's on every screen: ARM, then DISARM, while
 *        the pass-through is enabled.  The state and its reason move to
 *        the name slot.
 * @return The rectangle.
 */
static gfx_rect_t arm_rect(void)
{
    return ui_footer_rect(UI_FOOTER_HOLD);
}

/**
 * @brief Whether the middle slot carries ARM or DISARM: the pass-through is
 *        enabled on a linked IOmcu.
 * @return true when the middle slot carries ARM or DISARM.
 */
static bool arm_shown(void)
{
    const rx_pass_feed_t *f = rxp_ui_state();

    return f->up && f->has_page && f->enabled;
}

gfx_rect_t analyser_pass_switch_rect(void)
{
    return ui_footer_rect(UI_FOOTER_SETTINGS);
}

/**
 * @brief ON: the refusal that stands in the way, or 0.
 * @param bus The bus chosen, or found by AUTO; RXBUS_AUTO_ASK for none found.
 * @return 0 for none, 1 no IOmcu, 2 armed, 3 a bus the IOmcu does not decode,
 *         4 PPM with an IOmcu before 4.58, 5 CRSF with one before 4.60,
 *         6 AUTO chosen and no bus found, 7 an IOmcu without the page,
 *         8 no output mapped, 9 the outputs not read, 10 a binding that
 *         describes no pins (analyser_map_gap()).
 */
static int refusal(uint8_t bus)
{
    const rx_pass_feed_t *f = rxp_ui_state();

    if (!f->up) {
        return 1;
    }
    if (!f->has_page) {
        return 7;
    }
    if (!rxp_ui_editable()) {
        return 2;
    }
    const anm_gap_t gap = analyser_map_gap();
    if (gap != ANM_GAP_NONE) {
        /* An ON would open the line and drive nothing. */
        return gap == ANM_GAP_UNREAD ? 9 : gap == ANM_GAP_ODD ? 10 : 8;
    }
    if (bus == RXBUS_AUTO_ASK) {
        return 6;
    }
    if (!rxbus_on_outputs((rxbus_id_t)bus)) {
        return 3;
    }
    if (bus == (uint8_t)RXBUS_PPM && f->ppm_old) {
        return 4;
    }
    return (bus == (uint8_t)RXBUS_CRSF && f->crsf_old) ? 5 : 0;
}

/**
 * @brief DISARM pressed: every output off, as DISARM of LIVE, SWEEP and
 *        RUDDER does it (svs_all_off()): the bench to SAFE, PROG 5V and the
 *        PD mini's output off, whichever screen switched them on.
 */
static void disarm_press(void)
{
    servo_screen_rx_post(SERVO_CMD_DISARM, 0u);
    arm_end();
    analyser_supply_all_off();
}

/**
 * @brief A touch event for ARM and DISARM.
 * @param evt The event.
 * @return true when the event was theirs.
 */
static bool arm_event(const touch_event_t *evt)
{
    const gfx_rect_t r = arm_rect();
    const bool in = gfx_rect_contains(r, evt->point.x, evt->point.y);
    const rx_pass_feed_t *f = rxp_ui_state();

    if (evt->type == TOUCH_EVENT_DOWN) {
        if (!in || !arm_shown() || s_arm_press >= 0) {
            return false;
        }
        if (f->armed_own) {
            disarm_press();                    /* acts on the press */
            return true;
        }
        if (s_ask != 0u) {
            return true;                       /* an ARM is on its way */
        }
        if (arm_why() != NULL) {
            ui_action_refused(arm_why());
            return true;
        }
        ui_hold_begin(&s_arm_hold, (int)TX_HOLD_HINT_ARM);
        s_arm_press = (int)evt->point.id;
        return true;
    }
    if (s_arm_press < 0 || (int)evt->point.id != s_arm_press) {
        return false;
    }
    if (evt->type == TOUCH_EVENT_UP) {
        (void)ui_hold_end(&s_arm_hold, evt, r);
        s_arm_press = -1;
    } else if (!in && ui_hold_leave(&s_arm_hold)) {
        s_arm_press = -1;
    }
    return true;
}

bool analyser_pass_stop_press(const touch_event_t *evt)
{
    const rx_pass_feed_t *f = rxp_ui_state();

    if (evt->type != TOUCH_EVENT_DOWN) {
        return false;
    }
    if ((f->want_on || f->enabled)
        && gfx_rect_contains(analyser_pass_switch_rect(), evt->point.x,
                             evt->point.y)) {
        rx_pass_cmd_off();                      /* OFF acts on the press */
        arm_end();                              /* and ends an ARM with it */
        s_press = -1;
        return true;
    }
    if (arm_shown() && f->armed_own
        && gfx_rect_contains(arm_rect(), evt->point.x, evt->point.y)) {
        disarm_press();                         /* and so does DISARM */
        return true;
    }
    return false;
}

bool analyser_pass_safe_at(int x, int y)
{
    const rx_pass_feed_t *f = rxp_ui_state();

    /* OFF while the pass-through is on, DISARM while the bench is ARMED:
     * the controls that stop.  ON and ARM are not. */
    return ((f->want_on || f->enabled)
            && gfx_rect_contains(analyser_pass_switch_rect(), x, y))
           || (arm_shown() && f->armed_own && gfx_rect_contains(arm_rect(), x, y));
}

bool analyser_pass_hold_event(const touch_event_t *evt)
{
    /* The hold is its contact's: its moves and its release are routed here
     * whatever else is open or held, as SERVO's ARM hold takes its own
     * contact's events before anything else.  A second finger elsewhere
     * leaves the hold running, as there. */
    if (s_arm_press < 0 || evt->type == TOUCH_EVENT_DOWN
        || (int)evt->point.id != s_arm_press) {
        return false;
    }
    return arm_event(evt);
}

bool analyser_pass_event(const touch_event_t *evt, uint8_t port, uint8_t bus)
{
    if (arm_event(evt)) {
        return true;
    }
    const gfx_rect_t r = analyser_pass_switch_rect();
    const bool in = gfx_rect_contains(r, evt->point.x, evt->point.y);
    const rx_pass_feed_t *f = rxp_ui_state();
    const bool on = f->want_on || f->enabled;

    if (evt->type == TOUCH_EVENT_DOWN) {
        if (!in) {
            return false;
        }
        if (on) {
            /* OFF acts on the press. */
            rx_pass_cmd_off();
            arm_end();
            s_press = -1;
        } else {
            s_press = (int)evt->point.id;
        }
        return true;
    }
    if (s_press < 0 || (int)evt->point.id != s_press) {
        return false;
    }
    if (evt->type == TOUCH_EVENT_UP) {
        s_press = -1;
        if (in && touch_event_is_tap_up(evt)) {
            /* A refusal is also posted as an ON: the link module ends the
             * ask at once with the reason (RXP_R_ARMED, RXP_R_REFUSED,
             * RXP_R_PPM_OLD, RXP_R_CRSF_OLD, RXP_R_NO_BUS) and writes nothing to the
             * IOmcu, and the footer names it.  With no link, no page or no
             * output to drive the footer names that itself, and nothing is
             * posted. */
            switch (refusal(bus)) {
            case 0:
                rx_pass_cmd_on(port, bus);
                break;
            case 1:
                ui_action_refused(TR(RXP_REFUSE_LINK));
                break;
            case 7:
                ui_action_refused(TR(RXP_REFUSE_OLD));
                break;
            case 8:
                ui_action_refused(TR(RXP_LIST_NONE));
                break;
            case 9:
                ui_action_refused(TR(RXP_MAP_UNREAD));
                break;
            case 10:
                ui_action_refused(TR(OUT_NOT_MAPPED));
                break;
            case 2:
                ui_action_refused(TR(RXP_REFUSE_ARMED));
                rx_pass_cmd_on(port, bus);
                break;
            case 4:
                ui_action_refused(TR(RXP_REFUSE_PPM_OLD));
                rx_pass_cmd_on(port, bus);
                break;
            case 6:
                ui_action_refused(TR(RXP_REFUSE_NO_BUS));
                rx_pass_cmd_on(port, bus);
                break;
            case 5:
                ui_action_refused(TR(RXP_REFUSE_CRSF_OLD));
                rx_pass_cmd_on(port, bus);
                break;
            default:
                ui_action_refused(TR(RXP_REFUSE_BUS));
                rx_pass_cmd_on(port, bus);
                break;
            }
        }
    }
    return true;
}

void analyser_pass_pulses(bool shown)
{
    rxp_row_t rows[16];

    rx_pass_ends_post(shown && rxp_rows(rows) != 0u);
}

void analyser_pass_cancel(void)
{
    s_press = -1;
    /* A lost touch: the hold is dropped, an ARM not yet collected is
     * withdrawn, and any ARM in flight is answered with a DISARM. */
    arm_end();
    if (s_arm_press >= 0) {
        (void)ui_hold_left(&s_arm_hold);
        s_arm_press = -1;
    }
}

void analyser_pass_reset(void)
{
    ui_hold_reset(&s_arm_hold);
    s_arm_press = -1;
    s_press = -1;
    s_ticked = false;
    end_ownership();
}

void analyser_pass_leave(void)
{
    /* As SERVO and SERVO NODE do on leaving: an ARM this screen gave is
     * taken back, and the outputs let go.  The ownership outlives the
     * screen until the bench is seen SAFE (analyser_pass_watch_idle()). */
    analyser_pass_cancel();
    ui_hold_reset(&s_arm_hold);
}

/**
 * @brief The ownership of an ARM, every frame: the answer, the 3s wait, the
 *        pass-through or the link gone, a late ARM, SAFE confirmed.
 * @param dt_s The frame's time, s.
 */
static void watch(float dt_s)
{
    const rx_pass_feed_t *f = rxp_ui_state();
    const bool gone = !f->up || !f->has_page || !f->enabled;

    s_lock_s = s_lock_s > dt_s ? s_lock_s - dt_s : 0.0f;
    if (s_ask != 0u) {
        s_ask_s += dt_s;
        if (f->armed_own) {
            s_ask = 0u;                         /* answered */
            s_stamp = 0u;
        } else if (s_ask_s > ARM_WAIT_S) {
            /* No answer: fail toward off, and keep the ownership. */
            arm_end();
            ui_router_set_alert(TR(RXP_ARM_TIMEOUT));
        }
    }
    if (!s_arm_here) {
        return;
    }
    if (gone && !s_must_disarm) {
        arm_end();                              /* OFF, a STOP, a cut, a link lost */
    }
    if (f->armed_own && !s_seen_armed) {
        s_seen_armed = true;
        s_lock_s = 0.0f;                        /* ARMED locks the map now */
        s_stamp = 0u;                           /* it landed: answered */
        if (s_must_disarm || gone) {
            /* An ARM landed after its end: taken back. */
            (void)servo_screen_rx_post(SERVO_CMD_DISARM, 0u);
            s_must_disarm = true;
        }
    } else if (!f->armed_own && s_seen_armed) {
        end_ownership();                        /* SAFE confirmed */
    }
}

void analyser_pass_tick(float dt_s)
{
    s_ticked = true;
    ui_hold_flash_step(&s_arm_hold, dt_s);
    if (s_arm_press >= 0) {
        /* The pass-through went, or the bench armed, under the finger. */
        if (!arm_shown() || arm_why() != NULL) {
            (void)ui_hold_left(&s_arm_hold);
            s_arm_press = -1;
        } else if (ui_hold_tick(&s_arm_hold, dt_s)) {
            s_ask = ui_value_new_ask();
            s_ask_s = 0.0f;
            if (servo_screen_rx_post(SERVO_CMD_ARM, s_ask)) {
                s_stamp = s_ask;
                s_lock_s = MAP_LOCK_S;
                s_arm_here = true;
                s_must_disarm = false;          /* a new ARM, wanted */
                s_seen_armed = false;
            } else {
                /* A SERVO run holds the surface role. */
                s_ask = 0u;
                ui_action_refused(TR(RXP_REFUSE_SERVO));
            }
        }
    }
    watch(dt_s);
}

void analyser_pass_watch_idle(float dt_s)
{
    if (s_ticked) {
        s_ticked = false;                       /* the screen ticked */
        return;
    }
    watch(dt_s);
}

void analyser_pass_arm_refused(uint32_t ask)
{
    if (ask != 0u && ask == s_stamp) {
        end_ownership();                        /* refused, early or late */
    }
}

/**
 * @brief A signature of everything the part draws.
 * @return A hash of the report, the map and the press.
 */
static uint32_t signature(void)
{
    const rx_pass_feed_t *f = rxp_ui_state();
    rxp_row_t rows[16];
    const unsigned n = rxp_rows(rows);
    uint32_t h = GFX_KEY_SEED;

    h = gfx_key_bytes(h, f, sizeof(*f));
    for (unsigned i = 0u; i < n; ++i) {
        h = gfx_key_word(h, rows[i].out);
        h = gfx_key_word(h, rows[i].rx);
        h = gfx_key_word(h, rows[i].reverse ? 1u : 0u);
        h = gfx_key_word(h, rows[i].us);
    }
    h = gfx_key_word(h, (uint32_t)(s_press + 1));
    h = gfx_key_word(h, (uint32_t)(s_arm_press + 1)
                            ^ (s_ask != 0u ? 0x100u : 0u));
    h = gfx_key_word(h, analyser_pass_arming() ? 1u : 0u);
    return gfx_key_word(h, (uint32_t)(s_arm_hold.held_s * 20.0f)
                               ^ (uint32_t)s_arm_hold.flash_ms);
}

void analyser_pass_seed(void)
{
    s_sig = signature();
}

bool analyser_pass_changed(void)
{
    const uint32_t h = signature();

    if (h == s_sig) {
        return false;
    }
    s_sig = h;
    return true;
}

void analyser_pass_draw_footer(gfx_canvas_t *c, uint8_t bus)
{
    const rx_pass_feed_t *f = rxp_ui_state();
    const bool on = f->want_on || f->enabled;
    const gfx_rect_t r = analyser_pass_switch_rect();
    const gfx_rect_t st = arm_rect();
    char why[48];
    bool has_why = rxp_reason_text(f, why, sizeof(why));
    const int no = on ? 0 : refusal(bus);
    const bool no_map = no >= 8;
    if (no_map) {
        (void)snprintf(why, sizeof(why), "%s",
                       no == 8   ? TR(RXP_WHY_NO_MAP)
                       : no == 9 ? TR(RXP_WHY_UNREAD)
                                 : TR(RXP_WHY_ODD));
        has_why = true;
    }
    const bool warn = f->enabled
                      && f->state != (uint8_t)LINK_RXP_LIVE
                      && f->state != (uint8_t)LINK_RXP_HOLD;

    gfx_fill_rect(c, r.x, r.y, r.w, r.h, ui_theme_color(UI_C_BG));
    gfx_fill_rect(c, st.x, st.y, st.w, st.h, ui_theme_color(UI_C_BG));
    /* As OUTPUT ON and OFF: the label is what the press does, green ON,
     * red OFF.  Grey while no press switches it on. */
    ui_button_font(c, r, ui_tr(on ? TX_RXP_SWITCH_OFF : TX_RXP_SWITCH_ON),
                   ui_action_fill(on ? UI_ACTION_ACTIVE : UI_ACTION_AVAILABLE),
                   s_press >= 0, no == 0, UI_FONT_BODY);
    const gfx_rect_t nm = ui_footer_rect(UI_FOOTER_NAME);

    gfx_fill_rect(c, nm.x, nm.y, nm.w, nm.h, ui_theme_color(UI_C_BG));
    if (!arm_shown()) {
        ui_footer_name(c, nm, "RECEIVER", NULL, false);
        ui_footer_name(c, st, rxp_state_text(f->enabled ? f->state : 0u),
                       has_why ? why : NULL,
                       warn || no_map
                           || (!f->enabled && has_why && f->reason != 0u));
        return;
    }
    /* Enabled: ARM or DISARM in the middle slot, and the state with its
     * reason under the screen's name. */
    char line[96];
    const char *word = rxp_state_text(f->state);

    if (has_why && strlen(word) + 1u + strlen(why) <= 31u) {
        (void)snprintf(line, sizeof(line), "%s %s", word, why);
    } else {
        (void)snprintf(line, sizeof(line), "%s", has_why ? why : word);
    }
    ui_footer_name(c, nm, "RECEIVER", line, warn);
    if (f->armed_own) {
        ui_action_hold(c, st, TR(SV_DISARM), UI_ACTION_ACTIVE, UI_ACTION_ACTIVE,
                       &s_arm_hold, false, true, UI_FONT_BODY);
    } else {
        const bool waits = s_ask != 0u;

        ui_action_hold(c, st, waits ? TR(RXP_ARMING) : TR(SV_ARM_HOLD),
                       waits ? UI_ACTION_WAITING : UI_ACTION_AVAILABLE,
                       UI_ACTION_ACTIVE, &s_arm_hold, s_arm_press >= 0,
                       waits || arm_why() == NULL, UI_FONT_BODY);
    }
}

/**
 * @brief A row's value: the pulse as `1512us`, or the row's word.
 * @param r   The row.
 * @param buf Takes it.
 * @param cap Its size.
 */
static void us_text(const rxp_row_t *r, char *buf, size_t cap)
{
    const unsigned us = r->us;

    if (us == 0u) {
        (void)snprintf(buf, cap, "%s", r->word);
    } else {
        (void)snprintf(buf, cap, "%uus", us);
    }
}

gfx_rect_t analyser_pass_list_rect(int x, int y, unsigned n)
{
    /* A row is ROW_CELLS cells of 8 x 16 at most;
     * the head is 10 x 20 and the empty line 8 x 16. */
    const int row_w = (int)ROW_CELLS * 8;
    int w = gfx_text_width(&gfx_font_10x20, TR(RXP_LIST_HEAD), 1);
    int h = 28 + 16;

    if (n == 0u) {
        const int none = gfx_text_width(UI_FONT_FINE, TR(RXP_LIST_NONE), 1);

        w = none > w ? none : w;
    } else {
        const unsigned cols = n > (unsigned)COL_ROWS ? 2u : 1u;
        const unsigned rows = n > (unsigned)COL_ROWS ? (unsigned)COL_ROWS : n;
        const int rw = (int)(cols - 1u) * COL_PITCH + row_w;

        w = rw > w ? rw : w;
        h = 28 + (int)(rows - 1u) * ROW_PITCH + 16;
    }
    return (gfx_rect_t){ (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h };
}

void analyser_pass_draw_list(gfx_canvas_t *c, int x, int y)
{
    rxp_row_t rows[16];
    const unsigned n = rxp_rows(rows);

    gfx_text(c, x, y, TR(RXP_LIST_HEAD), &gfx_font_10x20,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    if (n == 0u) {
        gfx_text(c, x, y + 28, TR(RXP_LIST_NONE), UI_FONT_FINE,
                 ui_theme_color(UI_C_TEXT_FAINT), 1);
        return;
    }
    for (unsigned i = 0u; i < n; ++i) {
        char name[8];
        char val[16];
        char line[48];

        rxp_out_name(rows[i].out, name, sizeof(name));
        us_text(&rows[i], val, sizeof(val));
        (void)snprintf(line, sizeof(line), TR(RXP_LIST_ROW), name,
                       (unsigned)rows[i].rx, val);
        if (rows[i].reverse
            && strlen(line) + 1u + strlen(TR(RXP_LIST_REV)) <= ROW_CELLS) {
            /* `GPIO 13 <- CH16 FAILSAFE` has no room for it. */
            (void)snprintf(line + strlen(line), sizeof(line) - strlen(line),
                           " %s", TR(RXP_LIST_REV));
        }
        gfx_text(c, x + (int)(i / COL_ROWS) * COL_PITCH,
                 y + 28 + (int)(i % COL_ROWS) * ROW_PITCH, line,
                 UI_FONT_FINE,
                 ui_theme_color(rows[i].us != 0u ? UI_C_TEXT : UI_C_TEXT_FAINT),
                 1);
    }
}
