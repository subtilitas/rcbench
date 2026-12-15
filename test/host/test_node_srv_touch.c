/**
 * @file
 * @brief The servo node's touch (firmware/node/main/node_srv_touch.c): the
 *        press, the tap, the 2s hold and what each does on the screen.
 *
 * The failures this is about: a hold that fires a read early or late, fires
 * twice or after the finger left, a short gap in the reads that splits one
 * press into two, a tap on a tile that opens the wrong channel, and the
 * clock's wrap inside a press.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "node_srv_touch.h"
#include "node_srv_view.h"
#include "ui_layout.h"

/**
 * @brief Hold a finger down from @p t0, read every 20ms and once more at
 *        @p t0 + @p last.
 * @param t The touch.  @param t0 The press's start.  @param last The last read.
 * @return The hold's event count.
 */
static unsigned hold_until(nss_touch_t *t, uint32_t t0, uint32_t last)
{
    unsigned holds = 0u;
    CHECK_EQ(nss_touch_step(t, true, 10, 10, t0), NSS_EV_PRESS);
    for (uint32_t ms = 20u; ms < last; ms += 20u) {
        holds += nss_touch_step(t, true, 10, 10, t0 + ms) == NSS_EV_HOLD ? 1u : 0u;
    }
    holds += nss_touch_step(t, true, 10, 10, t0 + last) == NSS_EV_HOLD ? 1u : 0u;
    return holds;
}

TEST_CASE(the_hold_fires_at_2000ms_and_not_at_1999ms)
{
    nss_touch_t t;
    nss_touch_init(&t);
    CHECK_EQ(hold_until(&t, 1000u, 1999u), 0u);
    CHECK_EQ(nss_touch_step(&t, true, 10, 10, 1000u + 2000u), NSS_EV_HOLD);
    /* Once per press, never again while held. */
    CHECK_EQ(nss_touch_step(&t, true, 10, 10, 1000u + 2020u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, true, 10, 10, 1000u + 9000u), NSS_EV_NONE);
    /* The release after a hold is no tap. */
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 1000u + 9060u), NSS_EV_NONE);
    CHECK(!t.down);
}

TEST_CASE(a_release_at_1999ms_is_a_tap_and_never_a_hold)
{
    nss_touch_t t;
    nss_touch_init(&t);
    CHECK_EQ(hold_until(&t, 0u, 1999u), 0u);
    /* The finger gone after the read at 1999ms: no read sees it at 2000. */
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 2019u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 2058u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 2059u), NSS_EV_TAP);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 2079u), NSS_EV_NONE);
}

TEST_CASE(the_press_comes_on_the_first_read_and_a_gap_under_60ms_keeps_it)
{
    nss_touch_t t;
    nss_touch_init(&t);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 0u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, true, 200, 100, 20u), NSS_EV_PRESS);
    CHECK_EQ(t.x, 200);
    CHECK_EQ(t.y, 100);
    /* Two missed reads inside 60ms: still the press, no second PRESS. */
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 40u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 60u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, true, 205, 95, 79u), NSS_EV_NONE);
    CHECK_EQ(t.x, 200);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 138u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 139u), NSS_EV_TAP);
    CHECK_EQ(nss_touch_step(&t, true, 1, 1, 160u), NSS_EV_PRESS);
}

TEST_CASE(the_bar_fills_from_300ms_and_ends_with_the_hold)
{
    nss_touch_t t;
    nss_touch_init(&t);
    CHECK_EQ(nss_touch_progress(&t, 0u), 0u);
    (void)nss_touch_step(&t, true, 1, 1, 100u);
    CHECK_EQ(nss_touch_progress(&t, 399u), 0u);
    CHECK_EQ(nss_touch_progress(&t, 400u), 150u);
    CHECK_EQ(nss_touch_progress(&t, 1100u), 500u);
    CHECK_EQ(nss_touch_progress(&t, 2099u), 999u);
    CHECK_EQ(nss_touch_progress(&t, 5000u), 1000u);
    (void)nss_touch_step(&t, true, 1, 1, 2100u);
    CHECK_EQ(nss_touch_progress(&t, 2100u), 0u);
}

TEST_CASE(a_hold_across_the_clock_wrap_fires_on_time)
{
    nss_touch_t t;
    nss_touch_init(&t);
    const uint32_t t0 = 0xFFFFFF00u;
    CHECK_EQ(hold_until(&t, t0, 1999u), 0u);
    CHECK_EQ(nss_touch_step(&t, true, 1, 1, t0 + 2000u), NSS_EV_HOLD);
}

TEST_CASE(a_tap_opens_its_tile_and_the_band_brings_the_overview_back)
{
    nss_model_t m;
    memset(&m, 0, sizeof m);
    m.view = -1;
    m.n = 5u;
    static const uint8_t k_out[5] = { 0u, 2u, 3u, 6u, 8u };
    for (unsigned i = 0; i < m.n; ++i) {
        m.ch[i].k = k_out[i];
    }
    int k = -1;
    const gfx_rect_t r = nss_tile_rect(m.n, 4u);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, r.x + 5, r.y + 5, &k), NSS_ACT_OPEN);
    CHECK_EQ(k, 8);
    /* The press alone and the graph: nothing.  The overview's band: the
     * title opens the BOND screen, the link word and the pill nothing. */
    CHECK_EQ(nss_act(&m, NSS_EV_PRESS, r.x + 5, r.y + 5, &k), NSS_ACT_NONE);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 100, 60, &k), NSS_ACT_NONE);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 100, 5, &k), NSS_ACT_BOND_OPEN);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, NSS_DOT_X - 7, 21, &k), NSS_ACT_BOND_OPEN);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, NSS_DOT_X - 6, 5, &k), NSS_ACT_NONE);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, NSS_DOT_X - 7, NSS_TAP_MIN - 1, &k), NSS_ACT_BOND_OPEN);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, NSS_DOT_X - 7, NSS_TAP_MIN, &k), NSS_ACT_NONE);
    /* The hold anywhere resets the peaks, on either screen. */
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, 100, 60, &k), NSS_ACT_RESET_PEAKS);
    m.view = 8;
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, 100, 150, &k), NSS_ACT_RESET_PEAKS);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 100, NSS_BAND_H - 1, &k), NSS_ACT_BACK);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, NSS_W - 1, NSS_TAP_MIN - 1, &k), NSS_ACT_BACK);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 100, NSS_TAP_MIN, &k), NSS_ACT_NONE);
    CHECK_EQ(nss_act(&m, NSS_EV_NONE, 100, 5, &k), NSS_ACT_NONE);
}

/**
 * @brief Count the points of a box that are on the band's target.
 * @param m The model.  @param r The box.
 * @return The count.
 */
static unsigned title_points(const nss_model_t *m, gfx_rect_t r)
{
    unsigned n = 0u;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += nss_title_hit(m, x, y) ? 1u : 0u;
        }
    }
    return n;
}

TEST_CASE(the_title_target_is_a_finger_tall_and_leaves_the_buttons_theirs)
{
    /* The owner on board 4: only the glass's top edge opened the BOND
     * screen, the band's 22px being the target and RAIL's zone under it. */
    _Static_assert(NSS_TAP_MIN == UI_TAP_MIN, "the node's minimum is the panel's");
    nss_model_t m;
    memset(&m, 0, sizeof m);
    m.view = -1;
    m.n = 3u;
    for (unsigned i = 0; i < m.n; ++i) {
        m.ch[i].k = (uint8_t)i;
    }
    const gfx_rect_t t = nss_title_rect(&m);
    CHECK_EQ(t.x, 0);
    CHECK_EQ(t.y, 0);
    CHECK_EQ(t.w, NSS_DOT_X - 6);
    CHECK_EQ(t.h, NSS_TAP_MIN);
    /* Every point of the title's text is on the target. */
    const gfx_rect_t text = gfx_rect_make(NSS_TITLE_X, 3, 12 * 8, 16);
    CHECK_EQ(title_points(&m, text), (unsigned)(text.w * text.h));
    /* A square of UI_TAP_MIN fits on the target. */
    bool square = false;
    for (int x = 0; x + NSS_TAP_MIN <= t.w && !square; ++x) {
        square = title_points(&m, gfx_rect_make(x, 0, NSS_TAP_MIN, NSS_TAP_MIN))
                 == (unsigned)(NSS_TAP_MIN * NSS_TAP_MIN);
    }
    CHECK(square);
    /* No point of the RAIL button's zone is, and every tap there keeps its
     * meaning: nothing, RAIL OFF on the press with the rail on. */
    const gfx_rect_t rail = nss_rail_rect(false);
    const gfx_rect_t zone = gfx_rect_make(rail.x - NSS_ZONE_PAD, rail.y - NSS_ZONE_PAD,
                                          rail.w + 2 * NSS_ZONE_PAD,
                                          rail.h + 2 * NSS_ZONE_PAD);
    CHECK_EQ(title_points(&m, zone), 0u);
    int k = -1;
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, rail.x + 2, rail.y + 2, &k), NSS_ACT_NONE);
    m.rail_asked = true;
    CHECK_EQ(nss_act(&m, NSS_EV_PRESS, rail.x + 2, rail.y + 2, &k), NSS_ACT_RAIL_OFF);
    /* The link dot, its word and the pill are no target. */
    CHECK(!nss_title_hit(&m, NSS_DOT_X, 5));
    CHECK(!nss_title_hit(&m, NSS_PILL_X + 5, 5));
    /* The ARM card has none. */
    m.ask = true;
    CHECK_EQ(nss_title_rect(&m).w, 0);
    CHECK(!nss_title_hit(&m, 10, 5));
}

/**
 * @brief Slide a finger from one point to another in 20ms reads, 4px a
 *        read along the longer axis, then lift it; act on every event as
 *        the display task does.
 * @param m0 The model.  @param x0 The start.  @param y0 The start.
 * @param x1 The end.  @param y1 The end.
 * @param acts Receives the actions.  @param cap Its room.
 * @return The actions taken.
 */
static unsigned slide(const nss_model_t *m0, int x0, int y0, int x1, int y1,
                      nss_act_t *acts, unsigned cap)
{
    nss_model_t mm = *m0;
    nss_touch_t t;
    nss_touch_init(&t);
    const int dx = x1 - x0;
    const int dy = y1 - y0;
    const int span = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx)
                                                                : (dy < 0 ? -dy : dy);
    const int steps = span / 4 > 0 ? span / 4 : 1;
    unsigned n = 0u;
    uint32_t ms = 0u;
    for (int i = 0; i <= steps + 3; ++i, ms += 20u) {
        const int j = i < steps ? i : steps;
        const bool down = i <= steps;
        int k = -1;
        const nss_ev_t ev = nss_touch_step(&t, down, x0 + dx * j / steps, y0 + dy * j / steps, ms);
        if (ev == NSS_EV_PRESS) {
            nss_press_capture(&mm, t.x, t.y);
        }
        const nss_act_t a = nss_act(&mm, ev, t.x, t.y, &k);
        if (a != NSS_ACT_NONE && n < cap) {
            acts[n++] = a;
        }
    }
    return n;
}

TEST_CASE(a_drag_down_from_the_band_opens_bond_and_nothing_else)
{
    nss_model_t m;
    memset(&m, 0, sizeof m);
    m.view = -1;
    m.n = 3u;
    for (unsigned i = 0; i < m.n; ++i) {
        m.ch[i].k = (uint8_t)i;
    }
    m.data = NSS_DATA_OK;
    nss_act_t a[4];
    /* From anywhere in the band, the whole width, and 2px under it. */
    CHECK_EQ(slide(&m, 60, 5, 60, 5 + NSS_DRAG_MIN, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_BOND_OPEN);
    CHECK_EQ(slide(&m, NSS_W - 2, 10, NSS_W - 2, 120, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_BOND_OPEN);
    CHECK_EQ(slide(&m, 200, NSS_DRAG_TOP - 1, 200, 100, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_BOND_OPEN);
    /* A start under the band: nothing. */
    CHECK_EQ(slide(&m, 200, NSS_DRAG_TOP, 200, 120, a, 4u), 0u);
    /* Short of NSS_DRAG_MIN: a moved press, no drag, no tap. */
    CHECK_EQ(slide(&m, 60, 5, 60, 5 + NSS_DRAG_MIN - 4, a, 4u), 0u);
    /* Too far sideways: none; within NSS_DRAG_DRIFT: the drag. */
    CHECK_EQ(slide(&m, 150, 5, 150 + 3 * NSS_DRAG_DRIFT, 5 + NSS_DRAG_MIN, a, 4u), 0u);
    CHECK_EQ(slide(&m, 150, 5, 150 + NSS_DRAG_DRIFT, 5 + NSS_DRAG_MIN + 8, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_BOND_OPEN);
    /* Upward: nothing. */
    CHECK_EQ(slide(&m, 60, 120, 60, 5, a, 4u), 0u);
    /* The channel view and the ARM card: no BOND. */
    m.view = 1;
    CHECK_EQ(slide(&m, 60, 5, 60, 100, a, 4u), 0u);
    m.view = -1;
}

TEST_CASE(a_drag_never_presses_or_holds_rail)
{
    nss_model_t m;
    memset(&m, 0, sizeof m);
    m.view = -1;
    m.n = 3u;
    for (unsigned i = 0; i < m.n; ++i) {
        m.ch[i].k = (uint8_t)i;
    }
    m.data = NSS_DATA_OK;
    const gfx_rect_t r = nss_rail_rect(false);
    nss_act_t a[4];
    /* From the band onto RAIL, the rail on: the drag, no RAIL OFF. */
    m.rail_asked = true;
    CHECK_EQ(slide(&m, r.x + 20, 4, r.x + 20, r.y + 10, a, 4u), 0u);
    CHECK_EQ(slide(&m, r.x + 20, 4, r.x + 20, r.y + r.h + 30, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_BOND_OPEN);
    /* A drag down that starts on RAIL: RAIL OFF on its press, as before,
     * and no BOND. */
    CHECK_EQ(slide(&m, r.x + 20, r.y + 4, r.x + 20, r.y + 100, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_RAIL_OFF);
    /* The rail off: a press on RAIL that slides away and stays 2s arms no
     * RAIL ON; a stationary 2s on RAIL does. */
    m.rail_asked = false;
    nss_touch_t t;
    nss_touch_init(&t);
    int k = -1;
    CHECK_EQ(nss_touch_step(&t, true, r.x + 20, r.y + 10, 0u), NSS_EV_PRESS);
    nss_press_capture(&m, t.x, t.y);
    CHECK_EQ(m.hold_on, NSS_HOLD_RAIL);
    CHECK_EQ(nss_touch_step(&t, true, r.x + 20 + NSS_MOVE_TOL + 1, r.y + 10, 20u), NSS_EV_NONE);
    unsigned holds = 0u;
    for (uint32_t ms = 40u; ms <= 3000u; ms += 20u) {
        const nss_ev_t ev = nss_touch_step(&t, true, r.x + 20 + NSS_MOVE_TOL + 1, r.y + 10, ms);
        holds += nss_act(&m, ev, t.x, t.y, &k) == NSS_ACT_RAIL_ON ? 1u : 0u;
    }
    CHECK_EQ(holds, 0u);
    CHECK_EQ(nss_touch_progress(&t, 1000u), 0u);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 3100u), NSS_EV_SLID);
    nss_touch_init(&t);
    CHECK_EQ(nss_touch_step(&t, true, r.x + 20, r.y + 10, 0u), NSS_EV_PRESS);
    CHECK_EQ(nss_touch_step(&t, true, r.x + 20 + NSS_MOVE_TOL, r.y + 10 - NSS_MOVE_TOL, 1000u),
             NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, true, r.x + 20, r.y + 10, 2000u), NSS_EV_HOLD);
}

TEST_CASE(a_moved_press_on_the_arm_card_cancels_it_and_never_arms)
{
    nss_model_t m;
    memset(&m, 0, sizeof m);
    m.view = -1;
    m.ask = true;
    nss_act_t a[4];
    CHECK_EQ(slide(&m, 100, 100, 100, 200, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_ASK_CANCEL);
    CHECK_EQ(slide(&m, 100, 100, 160, 100, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_ASK_CANCEL);
    CHECK_EQ(slide(&m, 100, 5, 100, 200, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_ASK_CANCEL);
}

/**
 * @brief A model of 3 active outputs, the rail off, a panel linked, S2
 *        with a port switch.
 * @param m Receives it.
 */
static void rail_model(nss_model_t *m)
{
    memset(m, 0, sizeof *m);
    m->view = -1;
    m->n = 3u;
    m->on_ok = true;
    for (unsigned i = 0; i < m->n; ++i) {
        m->ch[i].k = (uint8_t)i;
    }
    m->ch[1].sw = true;
}

/**
 * @brief Run a press at a point from @p t0, read every 20ms up to @p last,
 *        and collect the actions.
 * @param m The model.  @param x The point.  @param y The point.
 * @param t0 The press's start.  @param last The last read.
 * @param acts Receives each read's action, @p cap at most.
 * @param cap Its room.
 * @return The reads that acted.
 */
static unsigned press_at(const nss_model_t *m0, int x, int y, uint32_t t0, uint32_t last,
                         nss_act_t *acts, unsigned cap)
{
    nss_model_t mm = *m0;
    const nss_model_t *m = &mm;
    nss_touch_t t;
    nss_touch_init(&t);
    unsigned n = 0u;
    for (uint32_t ms = 0u;; ms += 20u) {
        if (ms > last) {
            ms = last;
        }
        int k = -1;
        const nss_ev_t ev = nss_touch_step(&t, true, x, y, t0 + ms);
        if (ev == NSS_EV_PRESS) {
            nss_press_capture(&mm, t.x, t.y);   /* as the display task */
        }
        const nss_act_t a = nss_act(m, ev, t.x, t.y, &k);
        if (a != NSS_ACT_NONE && n < cap) {
            acts[n++] = a;
        }
        if (ms == last) {
            break;
        }
    }
    return n;
}

TEST_CASE(rail_on_needs_the_full_2s_hold_on_its_button)
{
    nss_model_t m;
    rail_model(&m);
    const gfx_rect_t r = nss_rail_rect(false);
    nss_act_t a[4];
    /* 1999ms on the button: nothing at all. */
    CHECK_EQ(press_at(&m, r.x + 10, r.y + 10, 500u, 1999u, a, 4u), 0u);
    /* 2000ms: RAIL ON once. */
    CHECK_EQ(press_at(&m, r.x + 10, r.y + 10, 500u, 2000u, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_RAIL_ON);
    CHECK_EQ(press_at(&m, r.x + 10, r.y + 10, 500u, 6000u, a, 4u), 1u);
    /* The zone reaches 4px past the button, not into the band. */
    CHECK_EQ(nss_hold_on(&m, r.x - 4, r.y), NSS_HOLD_RAIL);
    CHECK_EQ(nss_hold_on(&m, r.x - 5, r.y), NSS_HOLD_PEAKS);
    CHECK_EQ(nss_hold_on(&m, r.x + 10, NSS_BAND_H - 1), NSS_HOLD_PEAKS);
    /* A tap on it does nothing, and opens no tile. */
    int k = -1;
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, r.x + 10, r.y + 10, &k), NSS_ACT_NONE);
    /* The hold elsewhere resets the peaks. */
    CHECK_EQ(press_at(&m, 200, 100, 0u, 2000u, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_RESET_PEAKS);
}

TEST_CASE(rail_off_acts_on_the_press_and_the_hold_after_it_does_nothing)
{
    nss_model_t m;
    rail_model(&m);
    m.rail_asked = true;
    const gfx_rect_t r = nss_rail_rect(false);
    nss_act_t a[4];
    CHECK_EQ(press_at(&m, r.x + 50, r.y + 12, 0u, 0u, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_RAIL_OFF);
    /* Held on: no second action, no peaks reset, no RAIL ON. */
    CHECK_EQ(press_at(&m, r.x + 50, r.y + 12, 0u, 5000u, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_RAIL_OFF);
    CHECK_EQ(nss_hold_on(&m, r.x + 50, r.y + 12), NSS_HOLD_NONE);
    /* The channel view's RAIL button does the same. */
    m.view = 0;
    const gfx_rect_t rc = nss_rail_rect(true);
    CHECK_EQ(press_at(&m, rc.x + 5, rc.y + 5, 0u, 0u, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_RAIL_OFF);
    /* A press elsewhere switches nothing off. */
    m.view = -1;
    CHECK_EQ(press_at(&m, 200, 100, 0u, 0u, a, 4u), 0u);
}

TEST_CASE(the_rail_button_offers_no_on_while_the_data_is_not_ok)
{
    static const uint8_t k_data[] = { NSS_DATA_WAIT, NSS_DATA_LOST };
    for (size_t i = 0; i < sizeof k_data / sizeof k_data[0]; ++i) {
        nss_model_t m;
        rail_model(&m);
        m.data = k_data[i];
        m.on_ok = false;
        const gfx_rect_t r = nss_rail_rect(false);
        nss_act_t a[4];
        /* RAIL reads 0: the button does nothing, the hold is no RAIL ON. */
        CHECK_EQ(nss_hold_on(&m, r.x + 10, r.y + 10), NSS_HOLD_NONE);
        CHECK_EQ(press_at(&m, r.x + 10, r.y + 10, 0u, 3000u, a, 4u), 0u);
        /* RAIL on or unread: RAIL OFF on the press, and nothing after it. */
        m.rail_asked = true;
        CHECK_EQ(press_at(&m, r.x + 10, r.y + 10, 0u, 3000u, a, 4u), 1u);
        CHECK_EQ(a[0], NSS_ACT_RAIL_OFF);
    }
}

TEST_CASE(a_port_switches_on_with_its_hold_and_off_on_its_press)
{
    nss_model_t m;
    rail_model(&m);
    m.view = 1;
    const gfx_rect_t p = nss_port_rect();
    nss_act_t a[4];
    int k = -1;
    CHECK_EQ(press_at(&m, p.x + 5, p.y + 5, 0u, 1999u, a, 4u), 0u);
    CHECK_EQ(press_at(&m, p.x + 5, p.y + 5, 0u, 2000u, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_PORT_ON);
    nss_press_capture(&m, p.x + 5, p.y + 5);
    CHECK_EQ(m.hold_on, NSS_HOLD_PORT);
    CHECK_EQ(m.hold_k, 1);
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, p.x + 5, p.y + 5, &k), NSS_ACT_PORT_ON);
    CHECK_EQ(k, 1);
    m.ch[1].want = true;
    k = -1;
    CHECK_EQ(nss_act(&m, NSS_EV_PRESS, p.x + 5, p.y + 5, &k), NSS_ACT_PORT_OFF);
    CHECK_EQ(k, 1);
    CHECK_EQ(press_at(&m, p.x + 5, p.y + 5, 0u, 3000u, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_PORT_OFF);
    /* No port switch: the button does nothing either way. */
    m.view = 0;
    CHECK_EQ(press_at(&m, p.x + 5, p.y + 5, 0u, 3000u, a, 4u), 0u);
    CHECK_EQ(nss_hold_on(&m, p.x + 5, p.y + 5), NSS_HOLD_NONE);
    /* The overview has no PORT button: a hold there resets the peaks. */
    m.view = -1;
    CHECK_EQ(press_at(&m, p.x + 5, p.y + 5, 0u, 2000u, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_RESET_PEAKS);
}

TEST_CASE(a_hold_does_what_its_press_was_for_when_the_model_changes)
{
    /* RAIL OFF pressed; the ACK clears RAIL before the 2s: no RAIL ON. */
    nss_model_t m;
    rail_model(&m);
    m.rail_asked = true;
    const gfx_rect_t r = nss_rail_rect(false);
    int k = -1;
    CHECK_EQ(nss_act(&m, NSS_EV_PRESS, r.x + 5, r.y + 5, &k), NSS_ACT_RAIL_OFF);
    nss_press_capture(&m, r.x + 5, r.y + 5);
    m.rail_asked = false;                      /* the model after the OFF */
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, r.x + 5, r.y + 5, &k), NSS_ACT_NONE);
    /* PORT OFF pressed; the bit clears before the 2s: no PORT ON. */
    m.view = 1;
    m.ch[1].want = true;
    const gfx_rect_t p = nss_port_rect();
    CHECK_EQ(nss_act(&m, NSS_EV_PRESS, p.x + 5, p.y + 5, &k), NSS_ACT_PORT_OFF);
    nss_press_capture(&m, p.x + 5, p.y + 5);
    m.ch[1].want = false;
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, p.x + 5, p.y + 5, &k), NSS_ACT_NONE);
    /* A hold started on the peaks does not become a RAIL ON when the
     * channel view's RAIL button comes under the finger. */
    m.view = -1;
    m.rail_asked = false;
    nss_press_capture(&m, 200, 210);
    CHECK_EQ(m.hold_on, NSS_HOLD_PEAKS);
    m.view = 1;
    const gfx_rect_t rc = nss_rail_rect(true);
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, rc.x + 5, rc.y + 5, &k), NSS_ACT_RESET_PEAKS);
    /* A PORT hold captured on S2 switches S2 even if the view moved. */
    m.view = 1;
    nss_press_capture(&m, p.x + 5, p.y + 5);
    m.view = -1;
    k = -1;
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, p.x + 5, p.y + 5, &k), NSS_ACT_PORT_ON);
    CHECK_EQ(k, 1);
}

TEST_CASE(a_cancelled_press_neither_holds_nor_taps)
{
    nss_touch_t t;
    nss_touch_init(&t);
    CHECK_EQ(nss_touch_step(&t, true, 10, 10, 0u), NSS_EV_PRESS);
    CHECK_EQ(nss_touch_step(&t, true, 10, 10, 1000u), NSS_EV_NONE);
    nss_touch_cancel(&t);                      /* the link changed */
    CHECK_EQ(nss_touch_progress(&t, 1500u), 0u);
    CHECK_EQ(nss_touch_step(&t, true, 10, 10, 2000u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, true, 10, 10, 5000u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 5100u), NSS_EV_NONE);
    /* The next finger is a new press. */
    CHECK_EQ(nss_touch_step(&t, true, 10, 10, 6000u), NSS_EV_PRESS);
    CHECK_EQ(nss_touch_step(&t, true, 10, 10, 8000u), NSS_EV_HOLD);
    /* Without a press it changes nothing. */
    nss_touch_init(&t);
    nss_touch_cancel(&t);
    CHECK_EQ(nss_touch_step(&t, true, 1, 1, 0u), NSS_EV_PRESS);
}

TEST_CASE(the_link_key_moves_with_every_link_change)
{
    node_srv_view_t v;
    memset(&v, 0, sizeof v);
    v.pol.panel = NODE_SRV_LINKED;
    v.linked = true;
    const uint32_t k0 = nss_link_key(&v);
    CHECK_EQ(nss_link_key(&v), k0);
    v.pol.panel = NODE_SRV_PANEL_LOST;
    CHECK(nss_link_key(&v) != k0);
    v.pol.panel = NODE_SRV_STOPPED;
    CHECK(nss_link_key(&v) != k0);
    v.pol.panel = NODE_SRV_STANDALONE;
    CHECK(nss_link_key(&v) != k0);
    v.pol.panel = NODE_SRV_LINKED;
    v.pol.iomcu_lost = true;
    CHECK(nss_link_key(&v) != k0);
    v.pol.iomcu_lost = false;
    v.linked = false;
    CHECK(nss_link_key(&v) != k0);
    v.linked = true;
    v.pol.ka_stop = true;
    CHECK(nss_link_key(&v) != k0);
    v.pol.ka_stop = false;
    v.id_gen = 1u;                             /* re-linked: a new IDENTITY */
    CHECK(nss_link_key(&v) != k0);
}

TEST_CASE(the_controller_maps_onto_the_landscape_screen)
{
    int x = -1;
    int y = -1;
    nss_touch_map(0, 0, &x, &y);
    CHECK_EQ(x, 0);
    CHECK_EQ(y, NSS_H - 1);
    nss_touch_map(239, 319, &x, &y);
    CHECK_EQ(x, NSS_W - 1);
    CHECK_EQ(y, 0);
    nss_touch_map(-5, 400, &x, &y);
    CHECK_EQ(x, NSS_W - 1);
    CHECK_EQ(y, NSS_H - 1);
}

TEST_CASE(the_arm_card_arms_only_after_a_full_2s_hold)
{
    nss_model_t m;
    rail_model(&m);
    m.ask = true;
    m.ask_seq = 7u;
    nss_act_t a[4];
    /* Anywhere on the card, the RAIL button's place and a tile's too. */
    const gfx_rect_t r = nss_rail_rect(false);
    const int pts[][2] = { { 160, 140 }, { r.x + 10, r.y + 10 }, { 300, 220 } };
    for (unsigned i = 0u; i < 3u; ++i) {
        CHECK_EQ(press_at(&m, pts[i][0], pts[i][1], 0u, 1999u, a, 4u), 0u);
        CHECK_EQ(press_at(&m, pts[i][0], pts[i][1], 0u, 2000u, a, 4u), 1u);
        CHECK_EQ(a[0], NSS_ACT_ASK_ARM);
        CHECK_EQ(press_at(&m, pts[i][0], pts[i][1], 0u, 6000u, a, 4u), 1u);
    }
    /* The press captures the card it started on. */
    nss_press_capture(&m, 160, 140);
    CHECK_EQ(m.hold_on, NSS_HOLD_ASK);
    CHECK_EQ(m.hold_seq, 7u);
}

TEST_CASE(a_release_on_the_arm_card_cancels_it_and_taps_nothing_under_it)
{
    nss_model_t m;
    rail_model(&m);
    m.ask = true;
    nss_touch_t t;
    nss_touch_init(&t);
    int k = -1;
    CHECK_EQ(nss_touch_step(&t, true, 160, 140, 0u), NSS_EV_PRESS);
    nss_press_capture(&m, t.x, t.y);
    CHECK_EQ(nss_act(&m, NSS_EV_PRESS, t.x, t.y, &k), NSS_ACT_NONE);
    nss_ev_t ev = NSS_EV_NONE;
    for (uint32_t ms = 20u; ms <= 1980u && ev == NSS_EV_NONE; ms += 20u) {
        ev = nss_touch_step(&t, true, 160, 140, ms);
    }
    CHECK_EQ(ev, NSS_EV_NONE);
    for (uint32_t ms = 2000u; ev == NSS_EV_NONE && ms < 2200u; ms += 20u) {
        ev = nss_touch_step(&t, false, 0, 0, ms);
    }
    CHECK_EQ(ev, NSS_EV_TAP);
    CHECK_EQ(nss_act(&m, ev, t.x, t.y, &k), NSS_ACT_ASK_CANCEL);
    /* A tile's tap under the card opens nothing; the card closes. */
    const gfx_rect_t tile = nss_tile_rect(m.n, 0u);
    nss_press_capture(&m, tile.x + 5, tile.y + 5);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, tile.x + 5, tile.y + 5, &k), NSS_ACT_ASK_CANCEL);
}

TEST_CASE(rail_off_on_the_arm_card_acts_on_the_press_and_holds_to_nothing)
{
    nss_model_t m;
    rail_model(&m);
    m.ask = true;
    m.rail_asked = true;
    const gfx_rect_t r = nss_ask_rail_rect();
    nss_act_t a[4];
    CHECK_EQ(press_at(&m, r.x + 10, r.y + 10, 0u, 0u, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_RAIL_OFF);
    CHECK_EQ(press_at(&m, r.x + 10, r.y + 10, 0u, 5000u, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_RAIL_OFF);
    /* Without the rail asked for, its place is the card's like the rest. */
    m.rail_asked = false;
    CHECK_EQ(press_at(&m, r.x + 10, r.y + 10, 0u, 2000u, a, 4u), 1u);
    CHECK_EQ(a[0], NSS_ACT_ASK_ARM);
}

int main(void)
{
    RUN(the_hold_fires_at_2000ms_and_not_at_1999ms);
    RUN(the_arm_card_arms_only_after_a_full_2s_hold);
    RUN(a_release_on_the_arm_card_cancels_it_and_taps_nothing_under_it);
    RUN(rail_off_on_the_arm_card_acts_on_the_press_and_holds_to_nothing);
    RUN(a_release_at_1999ms_is_a_tap_and_never_a_hold);
    RUN(the_press_comes_on_the_first_read_and_a_gap_under_60ms_keeps_it);
    RUN(the_bar_fills_from_300ms_and_ends_with_the_hold);
    RUN(a_hold_across_the_clock_wrap_fires_on_time);
    RUN(a_tap_opens_its_tile_and_the_band_brings_the_overview_back);
    RUN(the_title_target_is_a_finger_tall_and_leaves_the_buttons_theirs);
    RUN(a_drag_down_from_the_band_opens_bond_and_nothing_else);
    RUN(a_drag_never_presses_or_holds_rail);
    RUN(a_moved_press_on_the_arm_card_cancels_it_and_never_arms);
    RUN(rail_on_needs_the_full_2s_hold_on_its_button);
    RUN(rail_off_acts_on_the_press_and_the_hold_after_it_does_nothing);
    RUN(the_rail_button_offers_no_on_while_the_data_is_not_ok);
    RUN(a_port_switches_on_with_its_hold_and_off_on_its_press);
    RUN(a_hold_does_what_its_press_was_for_when_the_model_changes);
    RUN(a_cancelled_press_neither_holds_nor_taps);
    RUN(the_link_key_moves_with_every_link_change);
    RUN(the_controller_maps_onto_the_landscape_screen);
    return test_summary("node_srv_touch");
}
