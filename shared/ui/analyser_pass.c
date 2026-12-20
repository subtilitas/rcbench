/**
 * @file
 * @brief The RECEIVER screen's pass-through part.  See analyser_pass.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "analyser_pass.h"

#include <stdio.h>
#include <string.h>

#include "rx_pass_link.h"
#include "rx_pass_map.h"
#include "rxbus.h"
#include "ui_footer.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/** @brief The list's row pitch, px. */
#define ROW_PITCH 24
/** @brief The list's column pitch, px. */
#define COL_PITCH 220
/** @brief Rows to a column: 8, so 16 outputs fill two columns. */
#define COL_ROWS 8

/** @brief The press on the switch, or -1. */
static int s_press = -1;
/** @brief A signature of what was drawn last. */
static uint32_t s_sig;

gfx_rect_t analyser_pass_switch_rect(void)
{
    return ui_footer_rect(UI_FOOTER_HOLD);
}

/**
 * @brief Whether the IOmcu decodes bus @p bus.
 * @param bus An rxbus_id_t.
 * @return true for S.BUS and SUMD.
 */
static bool bus_ok(uint8_t bus)
{
    return bus == (uint8_t)RXBUS_SBUS || bus == (uint8_t)RXBUS_SUMD;
}

/**
 * @brief ON: the refusal that stands in the way, or 0.
 * @param bus The bus chosen.
 * @return 0 for none, 1 not linked, 2 armed, 3 a bus the IOmcu does not decode.
 */
static int refusal(uint8_t bus)
{
    const rx_pass_feed_t *f = rxp_ui_state();

    if (!f->up || !f->has_page) {
        return 1;
    }
    if (!rxp_ui_editable()) {
        return 2;
    }
    return bus_ok(bus) ? 0 : 3;
}

bool analyser_pass_event(const touch_event_t *evt, uint8_t port, uint8_t bus)
{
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
            switch (refusal(bus)) {
            case 0:
                rx_pass_cmd_on(port, bus);
                break;
            case 1:
                ui_action_refused(TR(RXP_REFUSE_LINK));
                break;
            case 2:
                ui_action_refused(TR(RXP_REFUSE_ARMED));
                break;
            default:
                ui_action_refused(TR(RXP_REFUSE_BUS));
                break;
            }
        }
    }
    return true;
}

void analyser_pass_pulses(bool shown)
{
    rxp_row_t rows[16];

    rx_pass_us_post(shown && rxp_rows(rows) != 0u);
}

void analyser_pass_cancel(void)
{
    s_press = -1;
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
    uint32_t h = 2166136261u;
    const unsigned char *p = (const unsigned char *)f;

    for (size_t i = 0u; i < sizeof(*f); ++i) {
        h = (h ^ p[i]) * 16777619u;
    }
    for (unsigned i = 0u; i < n; ++i) {
        h = (h ^ rows[i].out) * 16777619u;
        h = (h ^ rows[i].rx) * 16777619u;
        h = (h ^ (rows[i].reverse ? 1u : 0u) ^ (rows[i].pulsing ? 2u : 0u))
            * 16777619u;
        h = (h ^ rows[i].us) * 16777619u;
    }
    return (h ^ (uint32_t)(s_press + 1)) * 16777619u;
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

void analyser_pass_draw_footer(gfx_canvas_t *c)
{
    const rx_pass_feed_t *f = rxp_ui_state();
    const bool on = f->want_on || f->enabled;
    const gfx_rect_t r = analyser_pass_switch_rect();
    const gfx_rect_t st = ui_footer_rect(UI_FOOTER_SETTINGS);
    char why[48];
    const bool has_why = rxp_reason_text(f, why, sizeof(why));
    const bool warn = f->enabled
                      && f->state != (uint8_t)LINK_RXP_LIVE
                      && f->state != (uint8_t)LINK_RXP_HOLD;

    gfx_fill_rect(c, r.x, r.y, r.w, r.h, ui_theme_color(UI_C_BG));
    gfx_fill_rect(c, st.x, st.y, st.w, st.h, ui_theme_color(UI_C_BG));
    ui_button_font(c, r, ui_tr(on ? TX_RXP_SWITCH_ON : TX_RXP_SWITCH_OFF),
                   on ? ui_theme_color(UI_C_OK) : ui_theme_color(UI_C_PANEL_HI),
                   s_press >= 0, true, UI_FONT_BODY);
    ui_footer_name(c, st, rxp_state_text(f->enabled ? f->state : 0u),
                   has_why ? why : NULL, warn || (!f->enabled && has_why
                                                  && f->reason != 0u));
}

/**
 * @brief @p us as `1,512us`, or `--` for none.
 * @param us  The value, us.
 * @param buf Takes it.
 * @param cap Its size.
 */
static void us_text(unsigned us, char *buf, size_t cap)
{
    if (us == 0u) {
        (void)snprintf(buf, cap, "--");
    } else if (us >= 1000u) {
        (void)snprintf(buf, cap, "%u,%03uus", us / 1000u, us % 1000u);
    } else {
        (void)snprintf(buf, cap, "%uus", us);
    }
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
        us_text(rows[i].pulsing ? rows[i].us : 0u, val, sizeof(val));
        (void)snprintf(line, sizeof(line), TR(RXP_LIST_ROW), name,
                       (unsigned)rows[i].rx, val);
        if (rows[i].reverse) {
            (void)snprintf(line + strlen(line), sizeof(line) - strlen(line),
                           " %s", TR(RXP_LIST_REV));
        }
        gfx_text(c, x + (int)(i / COL_ROWS) * COL_PITCH,
                 y + 28 + (int)(i % COL_ROWS) * ROW_PITCH, line,
                 UI_FONT_FINE,
                 ui_theme_color(rows[i].pulsing ? UI_C_TEXT : UI_C_TEXT_FAINT),
                 1);
    }
}
