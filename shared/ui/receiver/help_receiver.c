/**
 * @file
 * @brief RECEIVER's screen guide (analyser_help_int.h): two pages for each
 *        of its panes, CHANNELS, RAW DATA and MAPPING.
 *
 * Page 1, the dock on the right: the pane tabs, the bus, what the pane
 * shows and PROG 5V.  Page 2, the dock on the left: the port, the state, the
 * counters, the servo supply and PASS-THROUGH; ARM in the port's place while
 * the pass-through is on.
 *
 * A page is left out while its dock would cover a control that stops:
 * PASS-THROUGH OFF and the servo supply's OFF lie under a dock on the right,
 * PROG 5V OFF under one on the left, DISARM under both.  The rest shows
 * while ARMED as well.
 *
 * SPDX-License-Identifier: MIT
 */
#include "analyser_help_int.h"

#include <string.h>

#include "analyser_lanes_int.h"
#include "analyser_map_int.h"
#include "analyser_pass.h"
#include "analyser_raw_int.h"
#include "analyser_supply_int.h"
#include "prog5v_box.h"
#include "rx_pass_map.h"
#include "ui_footer.h"
#include "ui_help.h"
#include "ui_text.h"

/** @brief The controls that can stop: DISARM, PASS-THROUGH OFF and the OFF
 *         of either supply. */
#define STOPS 4

/** @brief A page's builder: fills @p p, a zeroed page. */
typedef void (*guide_fn)(ui_help_page_t *p, const analyser_help_view_t *view);

/**
 * @brief The button of the PROG 5V box, at the right end of the row's left
 *        half.
 * @return Its rect.
 */
static gfx_rect_t p5_button(void)
{
    return gfx_rect_make(ANS_ROW_X + ANS_BOX_W - PROG5V_BOX_BTN_W, ANR_P5_Y,
                         PROG5V_BOX_BTN_W, PROG5V_BOX_H);
}

/**
 * @brief Whether a dock on @p side leaves every control in view that stops
 *        something now.
 * @param side The dock's side.
 * @return True when a dock on @p side leaves every control in view that stops
 *         something now.
 */
static bool stops_in_view(ui_help_side_t side)
{
    const gfx_rect_t live = ui_help_live_rect(side);
    const gfx_rect_t at[STOPS] = { ui_footer_rect(UI_FOOTER_HOLD),
                                   analyser_pass_switch_rect(),
                                   p5_button(), analyser_supply_button() };
    for (int i = 0; i < STOPS; ++i) {
        const gfx_rect_t r = at[i];
        if (r.w > 0
            && analyser_screen()->safe_at(r.x + r.w / 2, r.y + r.h / 2)
            && (r.x < live.x || r.x + r.w > live.x + live.w)) {
            return false;
        }
    }
    return true;
}

/**
 * @brief What the pane shows: CHANNELS' lanes, RAW DATA's frame, MAPPING's
 *        first output or OPEN OUTPUTS.
 * @param p The page.  @param v The screen.
 */
static void add_pane(ui_help_page_t *p, const analyser_help_view_t *v)
{
    if (v->pane == ANALYSER_PANE_CHANNELS) {
        /* From CH02 on: the tab's badge stands over CH01's trace. */
        (void)ui_help_add_at(p, "CH02", TX_HG_RX_LANE,
                             gfx_rect_make(UI_MARGIN + 8, LANE_TOP + LANE_H,
                                           LANE_W, (ROWS - 1) * LANE_H - 4),
                             UI_HELP_AT_RIGHT);
        return;
    }
    if (v->pane == ANALYSER_PANE_RAW) {
        (void)ui_help_add_at(p, TR(AN_LAST_FRAME), TX_HG_RX_FRAME,
                             gfx_rect_make(UI_MARGIN + 8, ANL_LCARD_Y + 28,
                                           8 * RAW_PITCH_X,
                                           RAW_BAND_Y - ANL_LCARD_Y - 32),
                             UI_HELP_AT_RIGHT);
        (void)ui_help_add_at(p, TR(AN_STAT_PARITY), TX_HG_RX_COUNTS,
                             gfx_rect_make(UI_MARGIN + 8, RAW_BAND_Y - 2, 500,
                                           RAW_LINES * RAW_BAND_PITCH - 2),
                             UI_HELP_AT_RIGHT);
        return;
    }
    if (analyser_map_count() > 0u) {
        (void)ui_help_add_at(p, TR(HG_RX_OUTPUT_NAME), TX_HG_RX_OUTPUT,
                             analyser_map_face(0u), UI_HELP_AT_RIGHT);
        return;
    }
    const gfx_rect_t open = analyser_map_open_rect();
    if (open.w > 0) {
        (void)ui_help_add(p, TR(RXP_MAP_OPEN), TX_HG_RX_OPEN, open);
    }
}

/** @brief The line and the pane, the dock on the right.
 *  @param p The page.  @param v The screen. */
static void page_line(ui_help_page_t *p, const analyser_help_view_t *v)
{
    p->title = TX_HG_RX_TITLE_LINE;
    p->side = UI_HELP_DOCK_RIGHT;
    if (v->pane != ANALYSER_PANE_MAP) {
        /* The badge has room under this tab alone, and on MAPPING none. */
        (void)ui_help_add(p, TR(AN_TAB_MAP), TX_HG_RX_TABS, v->tab_map);
    }
    (void)ui_help_add(p, TR(AN_STAT_BUS), TX_HG_RX_BUS, v->bus_at);
    add_pane(p, v);
    if (prog5v_box_shown()) {
        (void)ui_help_add(p, TR(HG_RX_P5_NAME), TX_HG_RX_P5, p5_button());
    }
}

/** @brief The signal, the supply and the pass-through, the dock on the left.
 *  @param p The page.  @param v The screen. */
static void page_signal(ui_help_page_t *p, const analyser_help_view_t *v)
{
    const rx_pass_feed_t *f = rxp_ui_state();
    const bool on = f->want_on || f->enabled;

    p->title = TX_HG_RX_TITLE_SIGNAL;
    p->side = UI_HELP_DOCK_LEFT;
    if (!f->enabled) {
        (void)ui_help_add(p, TR(HG_RX_PORT_NAME), TX_HG_RX_PORT, v->port);
    }
    (void)ui_help_add(p, TR(SVN_L_STATE), TX_HG_RX_STATE, v->state);
    (void)ui_help_add(p, TR(AN_STAT_RATE), TX_HG_RX_RATE, v->counts);
    if (analyser_supply_button().w > 0) {
        (void)ui_help_add(p, TR(HG_RX_SUPPLY_NAME), TX_HG_RX_SUPPLY,
                          analyser_supply_button());
    }
    if (f->enabled) {
        (void)ui_help_add(p, TR(HG_RX_ARM_NAME), TX_HG_RX_ARM,
                          ui_footer_rect(UI_FOOTER_HOLD));
    }
    (void)ui_help_add(p, on ? TR(RXP_SWITCH_OFF) : TR(RXP_SWITCH_ON),
                      TX_HG_RX_PASS, analyser_pass_switch_rect());
}

/**
 * @brief The pages the screen offers as it is now.
 * @param v   The screen.
 * @param out Takes their builders, 2 at most.
 * @return Their count.
 */
static int pages_now(const analyser_help_view_t *v, guide_fn out[2])
{
    int n = 0;

    if (v->list) {
        return 0;
    }
    if (stops_in_view(UI_HELP_DOCK_RIGHT)) {
        out[n++] = page_line;
    }
    if (stops_in_view(UI_HELP_DOCK_LEFT)) {
        out[n++] = page_signal;
    }
    return n;
}

int receiver_help_count(void)
{
    analyser_help_view_t v;
    guide_fn f[2];

    analyser_help_view(&v);
    return pages_now(&v, f);
}

bool receiver_help_page(int i, ui_help_page_t *out)
{
    analyser_help_view_t v;
    guide_fn f[2];

    analyser_help_view(&v);
    if (out == NULL || i < 0 || i >= pages_now(&v, f)) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    out->armed_ok = true;
    f[i](out, &v);
    return true;
}
